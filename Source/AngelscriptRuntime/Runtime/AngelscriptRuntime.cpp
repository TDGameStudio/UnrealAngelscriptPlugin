#include "Runtime/AngelscriptRuntime.h"
#include "Runtime/AngelscriptRuntimeReloadService.h"
#include "Features/IModularFeatures.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "Core/AngelscriptType.h"
#include "UObject/GCObject.h"
#include "Core/AngelscriptSourceProvider.h"
#include "ClassGenerator/ASClass.h"
#include "UObject/ObjectKey.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UObjectGlobals.h"
#include "frontend/Unreal/AngelscriptUnrealPreprocessor.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Templates/UnrealTemplate.h"
#include "Misc/PackageName.h"
#include "StartAngelscriptHeaders.h"
#include "as_definitions.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_vm_object.h"
#include "EndAngelscriptHeaders.h"


namespace
{
    FString RuntimeSourceKey(const FString& AbsoluteFilename, const FString& VirtualPath)
    {
        return AbsoluteFilename.IsEmpty() ? VirtualPath : AbsoluteFilename;
    }

    // Freeze the exact authoritative text used by hashing and preprocessing. A save
    // during compilation is observed by the next request, never silently lost.
    bool ReadRuntimeSources(const TArray<FString>& Inputs, IAngelscriptSourceProvider& Provider,
        TArray<FAngelscriptSource>& Sources, TMap<FString,FAngelscriptHash256>& Hashes, FString& Diagnostic)
    {
        TArray<FAngelscriptSourceRoot> Roots;
        for (const FString& Input : Inputs)
        {
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(),Input);
            if (!IFileManager::Get().DirectoryExists(*Root))
            { Diagnostic=TEXT("Source directory does not exist: ")+Root; return false; }
            Roots.Add(FAngelscriptSourceRoot::FromGameRoot(Root));
        }
        Provider.FindSources(Roots,false,false,Sources);
        Sources.Sort([](const FAngelscriptSource& A,const FAngelscriptSource& B){ return A.Path<B.Path; });
        for (FAngelscriptSource& Source : Sources)
        {
            FString Text;
            if (Source.bHasSourceText) Text = FString(Source.GetSourceText());
            else if (!Provider.LoadSourceText(Source,Text))
            { Diagnostic=TEXT("Could not read Runtime source: ")+RuntimeSourceKey(Source.AbsoluteFilename, Source.VirtualPath.ToString()); return false; }
            Hashes.Add(RuntimeSourceKey(Source.AbsoluteFilename, Source.VirtualPath.ToString()),BuildAngelscriptSourceTextHash(Text));
            Source.SourceText=FUtf8String(Text);
            Source.bHasSourceText=true;
        }
        return true;
    }
}

struct FAngelscriptRuntime::FResources : FGCObject
{
	asCScriptEngine* Engine = nullptr;
	TSharedPtr<IAngelscriptSourceProvider> SourceProvider;
	TUniquePtr<FAngelscriptEngine> Context;
	FDelegateHandle PostReachabilityHandle;
	TSet<FObjectKey> DestructedInstances;
	TMap<FString,FAngelscriptHash256> PublishedSourceHashes;
	bool bReloadingSources = false;
	void AddReferencedObjects(FReferenceCollector& Collector) override
	{
		if (!Engine || !Context || !Context->GetTypeDatabase()) return;
		Context->CollectRuntimeGlobalReferences(Collector);
	}
	FString GetReferencerName() const override { return TEXT("FAngelscriptRuntime::FResources"); }
	void AttachObjectLifecycle()
	{
		check(Context && !PostReachabilityHandle.IsValid());
		PostReachabilityHandle = FCoreUObjectDelegates::PostReachabilityAnalysis.AddLambda([this]()
		{
			check(IsInGameThread());
			for (auto It = DestructedInstances.CreateIterator(); It; ++It)
				if (!It->ResolveObjectPtrEvenIfUnreachable()) It.RemoveCurrent();
			FAngelscriptEngineScope Scope(*Context);
			for (FRawObjectIterator It(true); It; ++It)
			{
				UObject* Object = static_cast<UObject*>(It->GetObject());
				if (!Object->IsUnreachable() || Object->HasAnyFlags(RF_ClassDefaultObject)) continue;
				UASClass* Class = UASClass::GetFirstASClass(Object);
				if (!Class || !Class->ScriptTypePtr || Class->OwnerScriptEngine != Engine) continue;
				const FObjectKey Key(Object);
				if (DestructedInstances.Contains(Key)) continue;
				DestructedInstances.Add(Key);
				Class->RuntimeDestroyObject(Object);
			}
		});
	}
	~FResources()
	{
		UnregisterGCObject();
		FCoreUObjectDelegates::PostReachabilityAnalysis.Remove(PostReachabilityHandle);
		if (Context) Context->RetireRuntimeContext();
		if (Engine) Engine->ShutDownAndRelease();
		// The compatibility state borrowed the SDK. Its destructor cannot release it.
		if (Context) Context->Engine = nullptr;
		Context.Reset();
	}
};

FAngelscriptRuntime::FAngelscriptRuntime() = default;
FAngelscriptRuntime::~FAngelscriptRuntime() { Stop(); }

void FAngelscriptRuntime::Start(const FAngelscriptRuntimeStartupRequest& Request)
{
	check(IsInGameThread());
	if (State != EAngelscriptRuntimeState::Stopped)
	{
		if (Request.bEngineInitialized) NotifyEngineInitialized();
		return;
	}
	Diagnostic.Reset();
	StartupFailureStage = EAngelscriptRuntimeState::Stopped;
	for (const FString& Root : Request.SourceRoots)
	{
		if (Root.TrimStartAndEnd().IsEmpty())
		{
			FailStartup(TEXT("A Runtime source root cannot be empty."));
			return;
		}
	}
	if (!FPackageName::IsValidLongPackageName(Request.ScriptPackageName, true) || !FPackageName::IsScriptPackage(Request.ScriptPackageName))
	{
		FailStartup(TEXT("Runtime requires a valid /Script/ package: ") + Request.ScriptPackageName);
		return;
	}
	StartupRequest = Request;
	DiscoveredSourceCount = 0;
	PublishedModuleCount = 0;
	bEngineInitialized = Request.bEngineInitialized;
	State = EAngelscriptRuntimeState::WaitingForHost;
	SourceRootsConfigured.Broadcast();
	if (Request.bHostModulesReady) NotifyHostModulesLoaded(true);
}

void FAngelscriptRuntime::NotifyHostModulesLoaded(bool bSucceeded)
{
	check(IsInGameThread());
	if (State != EAngelscriptRuntimeState::WaitingForHost) return;
	if (!bSucceeded)
	{
		FailStartup(TEXT("Required PostDefault modules did not finish loading successfully."));
		return;
	}
	PrepareHost();
}

void FAngelscriptRuntime::FailStartup(FString Message)
{
	Diagnostic = MoveTemp(Message);
	StartupFailureStage = State;
	State = EAngelscriptRuntimeState::Failed;
	PublishedModuleCount = 0;
	if (Resources)
	{
		Resources.Reset();
		++NativeEngineReleaseCount;
	}
}

void FAngelscriptRuntime::PrepareHost()
{
	State = EAngelscriptRuntimeState::PreparingHost;
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	if (!InjectedHostFailure.IsEmpty()) { FailStartup(InjectedHostFailure); return; }
#endif
	if (!FAngelscriptBind::EnsureProcessHostCollection(Diagnostic))
	{ FailStartup(Diagnostic); return; }
	const auto* Host = FAngelscriptBind::GetProcessHostCollection();
	const asCDefinitions* Definitions = Host ? Host->GetHostDefinitions() : nullptr;
	if (!Definitions || Definitions->GetState() != asEDefinitionState::Frozen)
	{ FailStartup(TEXT("Runtime startup requires frozen Host definitions.")); return; }
	auto Candidate = MakeUnique<FResources>();
	Candidate->SourceProvider = StartupRequest.SourceProvider.IsValid()
		? StartupRequest.SourceProvider : MakeShared<FAngelscriptDiskSourceProvider>();
	Candidate->Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	if (!Candidate->Engine)
	{ FailStartup(TEXT("Could not create the Runtime-owned native Engine.")); return; }
	++NativeEngineCreateCount;
	const bool bRequestedFloat64 = GetDefault<UAngelscriptSettings>()->bScriptFloatIsFloat64;
	const bool bNativeFloat64 = Candidate->Engine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
	if (bRequestedFloat64 != bNativeFloat64)
	{
		Candidate.Reset();
		++NativeEngineReleaseCount;
		FailStartup(TEXT("Requested script float setting does not match the immutable native Engine float profile."));
		return;
	}
	const asERegistrationResult Registered = Candidate->Engine->InjectDefinitions(*Definitions);
	if (Registered != asERegistrationResult::Succeeded && Registered != asERegistrationResult::AlreadyRegistered)
	{
		Candidate.Reset();
		++NativeEngineReleaseCount;
		FailStartup(FString::Printf(TEXT("Host definition injection failed: %d"), int32(Registered)));
		return;
	}
	for (asCGlobalProperty* Global : Definitions->GetGlobals())
	{
		if (!Global || !Global->IsNativeDeclaration()) continue;
		const auto Bound = Candidate->Engine->BindGlobalStorage(Global->GetStableKey(), Global->GetRegisteredAddress());
		if (Bound != asEByteCodeLinkStatus::Succeeded)
		{
			Candidate.Reset(); ++NativeEngineReleaseCount;
			FailStartup(FString::Printf(TEXT("Host global binding failed for %s: %d"), UTF8_TO_TCHAR(Global->name.AddressOf()), int32(Bound)));
			return;
		}
	}
	Resources = MoveTemp(Candidate);
	State = EAngelscriptRuntimeState::HostReady;
	StartupFailureStage = EAngelscriptRuntimeState::Stopped;
	if (!StartupRequest.SourceRoots.IsEmpty()) LoadInitialSources();
}

void FAngelscriptRuntime::LoadInitialSources()
{
	TGuardValue<bool> LoadingGuard(bLoadingInitialSources, true);
	State = EAngelscriptRuntimeState::LoadingSources;
	IAngelscriptSourceProvider& Provider = *Resources->SourceProvider;
	TArray<FAngelscriptSource> Sources;
	TMap<FString,FAngelscriptHash256> SourceHashes;
	if (!ReadRuntimeSources(StartupRequest.SourceRoots,Provider,Sources,SourceHashes,Diagnostic))
	{ FailStartup(Diagnostic); return; }
	DiscoveredSourceCount = Sources.Num();
	if (Sources.IsEmpty()) { State = EAngelscriptRuntimeState::HostReady; return; }
	Resources->Context = FAngelscriptEngine::CreateRuntimeContext(*Resources->Engine, Diagnostic);
	if (!Resources->Context) { FailStartup(Diagnostic); return; }
	Resources->Context->Dependencies = FAngelscriptEngineDependencies::CreateDefault();
	Resources->Context->Dependencies.SourceProvider = Resources->SourceProvider;
	for (const FString& Root : StartupRequest.SourceRoots)
		Resources->Context->AllScriptRoots.Add(FAngelscriptSourceRoot::FromGameRoot(
			FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Root)));
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	Resources->Context->RuntimePublicationFailureForTesting = InjectedPublicationFailure;
#endif
	// Scope retained callbacks to this borrowed context; never publish an ambient
	// primary Engine or route through the legacy initialization methods.
	bool bPublished = false;
	{
		FAngelscriptEngineScope Scope(*Resources->Context);
		bPublished = [&]()
		{
			State = EAngelscriptRuntimeState::Preprocessing;
			FAngelscriptPreprocessor Preprocessor(FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());
			Preprocessor.SetSourceProvider(&Provider);
			for (const FAngelscriptSource& Source : Sources) Preprocessor.AddSource(Source);
			if (!Preprocessor.Preprocess())
			{
				Diagnostic = TEXT("Preprocess failed: ") + Resources->Context->FormatDiagnostics();
				return false;
			}
			auto Modules = Preprocessor.GetModulesToCompile();
			State = EAngelscriptRuntimeState::Compiling;
			if (!Resources->Context->CompileRuntimeModules(Modules, StartupRequest.ScriptPackageName, [this]() { State = EAngelscriptRuntimeState::Publishing; }, Diagnostic)) return false;
			PublishedModuleCount = Modules.Num();
			State = EAngelscriptRuntimeState::Ready;
			return true;
		}();
	}
	if (!bPublished) { FailStartup(Diagnostic); return; }
	Resources->PublishedSourceHashes=MoveTemp(SourceHashes);
	Resources->AttachObjectLifecycle();
	InitialGenerationReady.Broadcast();
}

void FAngelscriptRuntime::NotifyEngineInitialized()
{
	check(IsInGameThread());
	// Engine readiness is a lifecycle fact even while a source candidate failed.
	if (State != EAngelscriptRuntimeState::Stopped && State != EAngelscriptRuntimeState::Stopping) bEngineInitialized = true;
}
void FAngelscriptRuntime::NotifyEngineShutdown() { bEngineInitialized = false; }
void FAngelscriptRuntime::Tick(float DeltaTime) { /* World services are integrated in the next milestone. */ }

void FAngelscriptRuntime::Stop()
{
	check(IsInGameThread());
	if (State == EAngelscriptRuntimeState::Stopped || State == EAngelscriptRuntimeState::Stopping) return;
	State = EAngelscriptRuntimeState::Stopping;
	bEngineInitialized = false;
	PublishedModuleCount = 0;
	Stopping.Broadcast();
	UPackage* StoppedPackage = (Resources && Resources->Context) ? Resources->Context->GetPackageInstance() : nullptr;
	if (Resources) { Resources.Reset(); ++NativeEngineReleaseCount; }
	for (IAngelscriptRuntimeReloadService* Service :
		IModularFeatures::Get().GetModularFeatureImplementations<IAngelscriptRuntimeReloadService>(
			IAngelscriptRuntimeReloadService::GetFeatureName()))
	{
		if (Service) Service->NotifyRuntimeStopped(StoppedPackage);
	}
	StartupRequest.SourceProvider.Reset();
	State = EAngelscriptRuntimeState::Stopped;
}
asIScriptEngine* FAngelscriptRuntime::GetScriptEngine() const { return Resources ? Resources->Engine : nullptr; }
UClass* FAngelscriptRuntime::FindScriptClass(const FString& Name) const
{
	if (!IsReady() || !Resources || !Resources->Context) return nullptr;
	auto Class = Resources->Context->GetClass(Name);
	return Class ? Class->Class : nullptr;
}

bool FAngelscriptRuntime::CanReloadSources() const
{
    if (bLoadingInitialSources || StartupRequest.SourceRoots.IsEmpty()) return false;
    if (IsReady() || State == EAngelscriptRuntimeState::HostReady) return true;
    return State == EAngelscriptRuntimeState::Failed
        && StartupFailureStage >= EAngelscriptRuntimeState::LoadingSources
        && StartupFailureStage <= EAngelscriptRuntimeState::Publishing;
}

EAngelscriptSourceReloadResult FAngelscriptRuntime::ReloadSources(EAngelscriptSourceReloadMode Mode)
{
    check(IsInGameThread());
    if (!CanReloadSources()) return EAngelscriptSourceReloadResult::NotReady;
    if (State == EAngelscriptRuntimeState::HostReady || State == EAngelscriptRuntimeState::Failed)
    {
        Diagnostic.Reset();
        // Empty startup retains its prepared SDK. A failed source candidate was
        // already released, so rebuild through the same frozen Host path.
        if (State == EAngelscriptRuntimeState::Failed) PrepareHost();
        else LoadInitialSources();
        return IsReady() ? EAngelscriptSourceReloadResult::Applied
            : State == EAngelscriptRuntimeState::Failed ? EAngelscriptSourceReloadResult::Failed
            : EAngelscriptSourceReloadResult::NoChanges;
    }
    if (!IsReady() || !Resources || !Resources->Context || Resources->bReloadingSources)
        return EAngelscriptSourceReloadResult::NotReady;
    // Reload only between script invocations. Never mutate the current VM stack.
    if (asIScriptContext* Active=asGetActiveContext(); Active && Active->GetEngine()==Resources->Engine)
        return EAngelscriptSourceReloadResult::NotReady;
    TGuardValue<bool> ReloadGuard(Resources->bReloadingSources,true);
    Diagnostic.Reset();
    IAngelscriptSourceProvider& Provider = *Resources->SourceProvider;
    TArray<FAngelscriptSource> Sources;
    TMap<FString,FAngelscriptHash256> Hashes;
    if (!ReadRuntimeSources(StartupRequest.SourceRoots,Provider,Sources,Hashes,Diagnostic))
        return EAngelscriptSourceReloadResult::Failed;
    if (Hashes.OrderIndependentCompareEqual(Resources->PublishedSourceHashes))
    {
        Resources->Context->Diagnostics.Reset();
        return EAngelscriptSourceReloadResult::NoChanges;
    }

    FAngelscriptEngine& Context=*Resources->Context;
    FAngelscriptEngineScope Scope(Context);
    Context.Diagnostics.Reset();
    FAngelscriptPreprocessor Preprocessor(FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());
    Preprocessor.SetSourceProvider(&Provider);
    for (const FAngelscriptSource& Source : Sources) Preprocessor.AddSource(Source);
    TArray<FString> RemovedModules;
    if (Mode == EAngelscriptSourceReloadMode::Structural)
    {
        // Compile deleted files as empty candidates first, so dependent modules
        // are checked before retiring their old types and execution routes.
        for (const auto& Module : Context.GetActiveModules())
        {
            bool bAnySourcePresent = false;
            for (const auto& Section : Module->Code)
                bAnySourcePresent |= Hashes.Contains(RuntimeSourceKey(Section.AbsoluteFilename, Section.VirtualPath));
            if (bAnySourcePresent) continue;
            RemovedModules.Add(Module->ModuleName);
            for (const auto& Section : Module->Code)
            {
                FAngelscriptSource Deleted = FAngelscriptSource::FromGameFile(Section.RelativeFilename, Section.AbsoluteFilename);
                Deleted.ModuleName = Module->ModuleName;
                if (!Section.VirtualPath.IsEmpty())
                    FAngelscriptVirtualPath::TryParse(Section.VirtualPath, Deleted.VirtualPath);
                Preprocessor.AddSource(Deleted, false, true);
            }
        }
    }
    if (!Preprocessor.Preprocess())
    {
        Diagnostic=TEXT("Source reload preprocessing failed: ")+Context.FormatDiagnostics();
        return EAngelscriptSourceReloadResult::Failed;
    }
    auto Modules=Preprocessor.GetModulesToCompile();
    const auto ActiveModules=Context.GetActiveModules();
    // Adding/removing files needs the editor's complete structural transaction.
    // Keep every active module available until that transaction is permitted.
    bool bSameModuleSet=Modules.Num()==ActiveModules.Num();
    for (const auto& Module : Modules)
        if (!Context.GetModuleByModuleName(Module->ModuleName).IsValid()) bSameModuleSet=false;
    if (!bSameModuleSet && Mode == EAngelscriptSourceReloadMode::Compatible)
    {
        Diagnostic=TEXT("Source file additions or removals require an editor structural reload.");
        return EAngelscriptSourceReloadResult::RequiresStructuralReload;
    }
    TUniquePtr<IAngelscriptRuntimeReloadSession> EditorReload;
    if (Mode == EAngelscriptSourceReloadMode::Structural)
    {
#if WITH_EDITOR
        auto Services = IModularFeatures::Get().GetModularFeatureImplementations<IAngelscriptRuntimeReloadService>(
            IAngelscriptRuntimeReloadService::GetFeatureName());
        if (Services.Num() != 1)
        {
            Diagnostic = TEXT("Structural reload requires one available Angelscript Editor reload service.");
            return EAngelscriptSourceReloadResult::RequiresStructuralReload;
        }
        EditorReload = Services[0]->BeginReload(Context, Diagnostic);
        if (!EditorReload) return EAngelscriptSourceReloadResult::RequiresStructuralReload;
#else
        Diagnostic = TEXT("Structural source reload is available only in the Editor.");
        return EAngelscriptSourceReloadResult::RequiresStructuralReload;
#endif
    }
    FAngelscriptCompileOptions Options;
    Options.bRejectStructuralChanges = Mode == EAngelscriptSourceReloadMode::Compatible;
    TArray<TSharedRef<FAngelscriptModuleDesc>> Compiled;
    TGuardValue<bool> HotReloadGuard(Context.bIsHotReloading,true);
    const ECompileType CompileType = Mode == EAngelscriptSourceReloadMode::Structural ? ECompileType::FullReload : ECompileType::SoftReloadOnly;
    const ECompileResult Result=Context.CompileModules(CompileType,Modules,Compiled,Options);
    if (Result!=ECompileResult::FullyHandled)
    {
        Diagnostic=Context.FormatDiagnostics();
        if (Diagnostic.IsEmpty()) Diagnostic=TEXT("Runtime source reload did not apply the complete candidate.");
        return Result==ECompileResult::ErrorNeedFullReload
            ? EAngelscriptSourceReloadResult::RequiresStructuralReload : EAngelscriptSourceReloadResult::Failed;
    }
    // CompileModules owns the existing all-module rollback and compatible class
    // update algorithms. Runtime ownership, package and engine remain stable.
    for (const FString& Module : RemovedModules) Context.DiscardModule(*Module);
    Resources->PublishedSourceHashes=MoveTemp(Hashes);
    DiscoveredSourceCount=Sources.Num();
    PublishedModuleCount=Context.GetActiveModules().Num();
    Context.PreviouslyFailedReloadFiles.Reset();
    Context.QueuedFullReloadFiles.Reset();
    return EAngelscriptSourceReloadResult::Applied;
}

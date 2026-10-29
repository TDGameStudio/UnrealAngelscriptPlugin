#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "UObject/GCObject.h"
#include "Core/AngelscriptSourceProvider.h"
#include "ClassGenerator/ASClass.h"
#include "UObject/ObjectKey.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UObjectGlobals.h"
#include "Preprocessor/AngelscriptPreprocessor.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "StartAngelscriptHeaders.h"
#include "as_definitions.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_vm_object.h"
#include "EndAngelscriptHeaders.h"

struct FAngelscriptRuntime::FResources : FGCObject
{
	asCScriptEngine* Engine = nullptr;
	TUniquePtr<FAngelscriptEngine> Context;
	FDelegateHandle PostReachabilityHandle;
	TSet<FObjectKey> DestructedInstances;
	void AddReferencedObjects(FReferenceCollector& Collector) override
	{
		if (!Engine || !Context || !Context->GetTypeDatabase()) return;
		const auto& Database = *Context->GetTypeDatabase();
		Engine->VisitScriptGlobalStorage([&](const asCDataType& Type, void* Storage)
		{
			asCTypeInfo* Info = Type.GetTypeInfo();
			if (!Info || !(Info->flags & asOBJ_REF) || !*static_cast<void**>(Storage)) return;
			bool IsUObject = false;
			if (Info->flags & asOBJ_SCRIPT_OBJECT) IsUObject = Info->GetUserData() != nullptr;
			else
			{
				const auto* Found = Database.TypesByAngelscriptName.Find(UTF8_TO_TCHAR(Info->GetName()));
				IsUObject = Found && (*Found)->IsObjectPointer();
			}
			if (IsUObject && !asVmHeaderFromPayload(*static_cast<void**>(Storage)))
				Collector.AddReferencedObject(*static_cast<UObject**>(Storage));
		});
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
#if WITH_DEV_AUTOMATION_TESTS
	if (!InjectedHostFailure.IsEmpty()) { FailStartup(InjectedHostFailure); return; }
#endif
	if (!FAngelscriptBind::EnsureProcessHostCollection(Diagnostic))
	{ FailStartup(Diagnostic); return; }
	const auto* Host = FAngelscriptBind::GetProcessHostCollection();
	const asCDefinitions* Definitions = Host ? Host->GetHostDefinitions() : nullptr;
	if (!Definitions || Definitions->GetState() != asEDefinitionState::Frozen)
	{ FailStartup(TEXT("Runtime startup requires frozen Host definitions.")); return; }
	auto Candidate = MakeUnique<FResources>();
	Candidate->Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	if (!Candidate->Engine)
	{ FailStartup(TEXT("Could not create the Runtime-owned native Engine.")); return; }
	++NativeEngineCreateCount;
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
	if (!StartupRequest.SourceRoots.IsEmpty()) LoadInitialSources();
}

void FAngelscriptRuntime::LoadInitialSources()
{
	State = EAngelscriptRuntimeState::LoadingSources;
	TArray<FAngelscriptSourceRoot> Roots;
	for (const FString& Input : StartupRequest.SourceRoots)
	{
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Input);
		if (!IFileManager::Get().DirectoryExists(*Root))
		{ FailStartup(TEXT("Source directory does not exist: ") + Root); return; }
		Roots.Add(FAngelscriptSourceRoot::FromGameRoot(Root));
	}
	FAngelscriptDiskSourceProvider Provider;
	TArray<FAngelscriptSource> Sources;
	Provider.FindSources(Roots, false, false, Sources);
	Sources.Sort([](const FAngelscriptSource& A, const FAngelscriptSource& B) { return A.Path < B.Path; });
	DiscoveredSourceCount = Sources.Num();
	if (Sources.IsEmpty()) { State = EAngelscriptRuntimeState::HostReady; return; }
	Resources->Context = FAngelscriptEngine::CreateRuntimeContext(*Resources->Engine, Diagnostic);
	if (!Resources->Context) { FailStartup(Diagnostic); return; }
#if WITH_DEV_AUTOMATION_TESTS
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
	Resources->AttachObjectLifecycle();
	InitialGenerationReady.Broadcast();
}

void FAngelscriptRuntime::NotifyEngineInitialized()
{
	check(IsInGameThread());
	if (State != EAngelscriptRuntimeState::Stopped && State != EAngelscriptRuntimeState::Stopping
		&& State != EAngelscriptRuntimeState::Failed) bEngineInitialized = true;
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
	if (Resources) { Resources.Reset(); ++NativeEngineReleaseCount; }
	State = EAngelscriptRuntimeState::Stopped;
}
asIScriptEngine* FAngelscriptRuntime::GetScriptEngine() const { return Resources ? Resources->Engine : nullptr; }
UClass* FAngelscriptRuntime::FindScriptClass(const FString& Name) const
{
	if (!IsReady() || !Resources || !Resources->Context) return nullptr;
	auto Class = Resources->Context->GetClass(Name);
	return Class ? Class->Class : nullptr;
}

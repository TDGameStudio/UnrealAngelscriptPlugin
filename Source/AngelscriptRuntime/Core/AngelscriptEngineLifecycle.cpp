#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptEngineInternal.h"
#include "AngelscriptBindDatabase.h"
#include "Binds/Bind_Delegates.h"
#include "Binds/Bind_FName.h"
#include "Binds/Bind_Primitives.h"
#include "Binds/Bind_UEnum.h"
#include "Binds/Bind_UObject_Runtime.h"
#include "Binds/Bind_UStruct.h"
#include "Binds/Helper_GetTypeInfo.h"
#include "Binds/Helper_ToString.h"
#include "ClassGenerator/ASStruct.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "Engine/Engine.h"
#include "HAL/PlatformProcess.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Runtime/AngelscriptGlobalReferences.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "as_module.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "as_thread.h"
#include "as_typeinfo.h"
#include "EndAngelscriptHeaders.h"
#include "Debugging/AngelscriptDebugServer.h"

#include "Binds/BlueprintEventSignatureRegistry.h"
#include "ClassGenerator/ASClass.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Core/AngelscriptDocs.h"
#include "Core/AngelscriptSettings.h"
#include "Core/AngelscriptSourceProvider.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "Core/AngelscriptType.h"
#include "Async/ParallelFor.h"
#include "Features/IModularFeatures.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ModuleCache/AngelscriptModuleCachePlanner.h"
#include "Runtime/AngelscriptRuntimeReloadService.h"
#include "RuntimeJIT/AngelscriptJITCoordinator.h"
#include "Templates/UnrealTemplate.h"
#include "UObject/GCObject.h"
#include "UObject/ObjectKey.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"

#include "StartAngelscriptHeaders.h"
#include "as_bytecode_image.h"
#include "as_definitions.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_vm_object.h"
#include "EndAngelscriptHeaders.h"

namespace AngelscriptEngineLifecycle_Private
{
	FString RuntimeSourceKey(const FString& AbsoluteFilename, const FString& VirtualPath)
	{
		return AbsoluteFilename.IsEmpty() ? VirtualPath : AbsoluteFilename;
	}

	// Freeze the exact authoritative text used by hashing and preprocessing. A save
	// during compilation is observed by the next request, never silently lost.
	bool DiscoverRuntimeSources(
		const TArray<FString>& Inputs,
		IAngelscriptSourceProvider& Provider,
		TArray<FAngelscriptSource>& Sources,
		FString& OutDiagnostic)
	{
		TArray<FAngelscriptSourceRoot> Roots;
		for (const FString& Input : Inputs)
		{
			const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Input);
			if (!IFileManager::Get().DirectoryExists(*Root))
			{
				OutDiagnostic = TEXT("Source directory does not exist: ") + Root;
				return false;
			}
			Roots.Add(FAngelscriptSourceRoot::FromGameRoot(Root));
		}

		Provider.FindSources(Roots, false, false, Sources);
		Sources.Sort([](const FAngelscriptSource& A, const FAngelscriptSource& B)
		{
			return A.Path < B.Path;
		});
		return true;
	}

	bool ResolveRuntimeSourceHashes(
		TArray<FAngelscriptSource>& Sources,
		IAngelscriptSourceProvider& Provider,
		const UE::Angelscript::ModuleCache::FModuleCacheIndex* CachedIndex,
		const bool bStrictHashMode,
		TMap<FString, FAngelscriptHash256>& OutHashes,
		TMap<FString, TPair<int64, int64>>& OutFileStats,
		int32& OutStatFastPathFiles,
		int32& OutHashedFallbackFiles,
		FString& OutDiagnostic)
	{
		using namespace UE::Angelscript::ModuleCache;

		OutStatFastPathFiles = 0;
		OutHashedFallbackFiles = 0;
		const int32 SourceCount = Sources.Num();
		if (SourceCount == 0)
		{
			return true;
		}

		// Build (ModuleName + '\n' + RelativePath) -> cached entry lookup when Stat fast-path is eligible.
		TMap<FString, const FSourceFileHashEntry*> CachedEntryLookup;
		if (CachedIndex != nullptr && !bStrictHashMode)
		{
			CachedEntryLookup.Reserve(SourceCount);
			for (const TPair<FString, FModuleCacheHeader>& ModPair : CachedIndex->Modules)
			{
				for (const FSourceFileHashEntry& Entry : ModPair.Value.SourceFileHashes)
				{
					CachedEntryLookup.Add(ModPair.Key + TEXT("\n") + Entry.RelativePath, &Entry);
				}
			}
		}

		const int64 NowUtcTicks = FDateTime::UtcNow().GetTicks();
		static constexpr int64 RacyMTimeGuardTicks = 2 * ETimespan::TicksPerSecond;

		TArray<FUtf8String> LoadedUtf8;
		LoadedUtf8.SetNum(SourceCount);
		TArray<FAngelscriptHash256> ComputedHashes;
		ComputedHashes.SetNum(SourceCount);
		TArray<TPair<int64, int64>> QueriedStats;
		QueriedStats.Init(TPair<int64, int64>(-1, 0), SourceCount);
		TArray<bool> HasStat;
		HasStat.Init(false, SourceCount);
		TArray<bool> UsedStatFastPath;
		UsedStatFastPath.Init(false, SourceCount);
		TArray<bool> LoadSucceeded;
		LoadSucceeded.Init(false, SourceCount);

		auto ProcessOne = [&](int32 Index)
		{
			const FAngelscriptSource& Source = Sources[Index];
			int64 FileSizeBytes = -1;
			int64 MTimeTicks = 0;
			const bool bGotStat = Provider.QuerySourceFileStat(Source, FileSizeBytes, MTimeTicks);
			if (bGotStat)
			{
				QueriedStats[Index] = TPair<int64, int64>(FileSizeBytes, MTimeTicks);
				HasStat[Index] = true;
			}

			if (CachedIndex != nullptr && !bStrictHashMode && bGotStat && !Source.bHasSourceText)
			{
				const FString ModuleName = !Source.ModuleName.IsEmpty()
					? Source.ModuleName
					: Source.VirtualPath.ToModuleName();
				const FString RelPath = !Source.RelativeFilename.IsEmpty() ? Source.RelativeFilename : Source.Path;
				if (const FSourceFileHashEntry* const* FoundEntryPtr = CachedEntryLookup.Find(ModuleName + TEXT("\n") + RelPath))
				{
					const FSourceFileHashEntry* CachedEntry = *FoundEntryPtr;
					const bool bStatMatches = CachedEntry != nullptr
						&& CachedEntry->FileSizeBytes >= 0
						&& CachedEntry->FileSizeBytes == FileSizeBytes
						&& CachedEntry->MTimeTicks > 0
						&& CachedEntry->MTimeTicks == MTimeTicks;
					const bool bNotFuture = MTimeTicks <= NowUtcTicks;
					const bool bOutsideRacyWindow = bNotFuture && (NowUtcTicks - MTimeTicks) >= RacyMTimeGuardTicks;
					if (bStatMatches && bOutsideRacyWindow)
					{
						ComputedHashes[Index] = CachedEntry->ContentHash;
						UsedStatFastPath[Index] = true;
						LoadSucceeded[Index] = true;
						return;
					}
				}
			}

			FUtf8String TextUtf8;
			if (Source.bHasSourceText)
			{
				TextUtf8 = Source.GetSourceText();
			}
			else if (!Provider.LoadSourceUtf8(Source, TextUtf8))
			{
				return;
			}
			ComputedHashes[Index] = BuildAngelscriptSourceTextHashUtf8(FUtf8StringView(TextUtf8));
			LoadedUtf8[Index] = MoveTemp(TextUtf8);
			LoadSucceeded[Index] = true;
		};

		const int32 Workers = FAngelscriptThreadingPolicy::ResolveCompilerWorkerCount();
		if (Workers > 1 && SourceCount > 1)
		{
			ParallelFor(SourceCount, ProcessOne, EParallelForFlags::Unbalanced);
		}
		else
		{
			for (int32 i = 0; i < SourceCount; ++i)
			{
				ProcessOne(i);
			}
		}

		for (int32 i = 0; i < SourceCount; ++i)
		{
			FAngelscriptSource& Source = Sources[i];
			const FString Key = RuntimeSourceKey(Source.AbsoluteFilename, Source.VirtualPath.ToString());
			if (!LoadSucceeded[i])
			{
				OutDiagnostic = TEXT("Could not read Runtime source: ") + Key;
				return false;
			}
			OutHashes.Add(Key, ComputedHashes[i]);
			if (HasStat[i])
			{
				OutFileStats.Add(Key, QueriedStats[i]);
			}
			if (UsedStatFastPath[i])
			{
				++OutStatFastPathFiles;
			}
			else
			{
				++OutHashedFallbackFiles;
				if (!Source.bHasSourceText)
				{
					Source.SourceText = MoveTemp(LoadedUtf8[i]);
					Source.bHasSourceText = true;
				}
			}
		}
		return true;
	}

	bool ReadRuntimeSources(
		const TArray<FString>& Inputs,
		IAngelscriptSourceProvider& Provider,
		TArray<FAngelscriptSource>& Sources,
		TMap<FString, FAngelscriptHash256>& Hashes,
		FString& OutDiagnostic,
		TMap<FString, TPair<int64, int64>>* OutFileStats = nullptr)
	{
		if (!DiscoverRuntimeSources(Inputs, Provider, Sources, OutDiagnostic))
		{
			return false;
		}
		TMap<FString, TPair<int64, int64>> LocalStats;
		int32 FastCount = 0;
		int32 FallbackCount = 0;
		if (!ResolveRuntimeSourceHashes(
			Sources,
			Provider,
			/*CachedIndex=*/ nullptr,
			/*bStrictHashMode=*/ true,
			Hashes,
			OutFileStats != nullptr ? *OutFileStats : LocalStats,
			FastCount,
			FallbackCount,
			OutDiagnostic))
		{
			return false;
		}
		return true;
	}
}

struct FAngelscriptEngine::FManagedLifecycle final : FGCObject
{
	FAngelscriptEngine& Owner;
	TSharedPtr<IAngelscriptSourceProvider> SourceProvider;
	FDelegateHandle PostReachabilityHandle;
	TSet<FObjectKey> DestructedInstances;
	TMap<FString, FAngelscriptHash256> PublishedSourceHashes;
	bool bReloadingSources = false;

	explicit FManagedLifecycle(FAngelscriptEngine& InOwner)
		: Owner(InOwner)
	{
	}

	virtual void AddReferencedObjects(FReferenceCollector& Collector) override
	{
		if (!Owner.Engine || !Owner.GetTypeDatabase())
		{
			return;
		}
		Owner.CollectRuntimeGlobalReferences(Collector);
	}

	virtual FString GetReferencerName() const override
	{
		return TEXT("FAngelscriptEngine::FManagedLifecycle");
	}

	void AttachObjectLifecycle()
	{
		check(!PostReachabilityHandle.IsValid());
		PostReachabilityHandle = FCoreUObjectDelegates::PostReachabilityAnalysis.AddLambda([this]()
		{
			check(IsInGameThread());
			for (auto It = DestructedInstances.CreateIterator(); It; ++It)
			{
				if (!It->ResolveObjectPtrEvenIfUnreachable())
				{
					It.RemoveCurrent();
				}
			}

			if (!Owner.Engine)
			{
				return;
			}

			FAngelscriptEngineScope Scope(Owner);
			for (FRawObjectIterator It(true); It; ++It)
			{
				UObject* Object = static_cast<UObject*>(It->GetObject());
				if (!Object->IsUnreachable() || Object->HasAnyFlags(RF_ClassDefaultObject))
				{
					continue;
				}
				UASClass* Class = UASClass::GetFirstASClass(Object);
				if (!Class || !Class->ScriptTypePtr || Class->OwnerScriptEngine != Owner.Engine)
				{
					continue;
				}
				const FObjectKey Key(Object);
				if (DestructedInstances.Contains(Key))
				{
					continue;
				}
				DestructedInstances.Add(Key);
				Class->RuntimeDestroyObject(Object);
			}
		});
	}

	void DetachObjectLifecycle()
	{
		if (PostReachabilityHandle.IsValid())
		{
			FCoreUObjectDelegates::PostReachabilityAnalysis.Remove(PostReachabilityHandle);
			PostReachabilityHandle.Reset();
		}
		DestructedInstances.Reset();
	}

	virtual ~FManagedLifecycle() override
	{
		UnregisterGCObject();
		DetachObjectLifecycle();
	}
};

void FAngelscriptEngine::FManagedLifecycleDeleter::operator()(FManagedLifecycle* Ptr) const
{
	delete Ptr;
}

void FAngelscriptEngine::ReleaseManagedEngineResources()
{
	if (ManagedLifecycle)
	{
		ManagedLifecycle.Reset();
	}

	if (Engine != nullptr)
	{
		RetireRuntimeContext();
		asCScriptEngine* ScriptEngine = Engine;
		Engine = nullptr;
		ScriptEngine->ShutDownAndRelease();
		++NativeEngineReleaseCount;
	}

	TypeDatabase.Reset();
	BindState.Reset();
	ToStringList.Reset();
	BindDatabase.Reset();
	BlueprintEventSignatureRegistry.Reset();
	DocumentationState.Reset();
	Diagnostics.Reset();
	AllScriptRoots.Reset();
	ClassAnalyze.Unbind();
	PreGenerateClasses.Clear();
	PostCompileClassCollection.Clear();
	OnClassReload.Clear();
	OnStructReload.Clear();
	OnDelegateReload.Clear();
	OnEnumChanged.Clear();
	OnEnumCreated.Clear();
	OnFullReload.Clear();
	OnPostReload.Clear();
	ModuleDependencyIndex.Reset();
	PendingDependencyRequirements.Reset();
	LastHotReloadCompiledModuleNames.Reset();
	bIsInitialCompileFinished = false;
	bReadyForPublication = false;
}

void FAngelscriptEngine::Start(const FAngelscriptEngineStartupRequest& Request)
{
	check(IsInGameThread());
	bRuntimeContext = true;

	if (EngineState != EAngelscriptEngineState::Stopped)
	{
		if (Request.bEngineInitialized)
		{
			NotifyEngineInitialized();
		}
		return;
	}

	FlushPendingCacheWrites();

	StartupDiagnostic.Reset();
	StartupFailureStage = EAngelscriptEngineState::Stopped;
	for (const FString& Root : Request.SourceRoots)
	{
		if (Root.TrimStartAndEnd().IsEmpty())
		{
			FailStartup(TEXT("A Runtime source root cannot be empty."));
			return;
		}
	}
	for (const FAngelscriptInMemorySource& MemSource : Request.InMemorySources)
	{
		if (MemSource.VirtualPath.TrimStartAndEnd().IsEmpty())
		{
			FailStartup(TEXT("An in-memory Runtime source VirtualPath cannot be empty."));
			return;
		}
	}

	if (!FPackageName::IsValidLongPackageName(Request.ScriptPackageName, true)
		|| !FPackageName::IsScriptPackage(Request.ScriptPackageName))
	{
		FailStartup(TEXT("Runtime requires a valid /Script/ package: ") + Request.ScriptPackageName);
		return;
	}

	StartupRequest = Request;
	DiscoveredSourceCount = 0;
	PublishedModuleCount = 0;
	bEngineInitialized = Request.bEngineInitialized;
	EngineState = EAngelscriptEngineState::WaitingForHost;
	SourceRootsConfigured.Broadcast();
	if (Request.bHostModulesReady)
	{
		NotifyHostModulesLoaded(true);
	}
}

void FAngelscriptEngine::NotifyHostModulesLoaded(bool bSucceeded)
{
	check(IsInGameThread());
	if (EngineState != EAngelscriptEngineState::WaitingForHost)
	{
		return;
	}
	if (!bSucceeded)
	{
		FailStartup(TEXT("Required PostDefault modules did not finish loading successfully."));
		return;
	}
	PrepareHost();
}

void FAngelscriptEngine::FailStartup(FString Message)
{
	StartupDiagnostic = MoveTemp(Message);
	StartupFailureStage = EngineState;
	EngineState = EAngelscriptEngineState::Failed;
	PublishedModuleCount = 0;
	ReleaseManagedEngineResources();
}

void FAngelscriptEngine::PrepareHost()
{
	EngineState = EAngelscriptEngineState::PreparingHost;
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	if (!InjectedHostFailure.IsEmpty())
	{
		FailStartup(InjectedHostFailure);
		return;
	}
#endif

	if (!FAngelscriptBind::EnsureSharedDefinitionsCollection(StartupDiagnostic))
	{
		FailStartup(StartupDiagnostic);
		return;
	}

	const auto* Host = FAngelscriptBind::GetSharedDefinitionsCollection();
	const asCDefinitions* Definitions = Host ? Host->GetSharedDefinitions() : nullptr;
	if (!Definitions || Definitions->GetState() != asEDefinitionState::Frozen)
	{
		FailStartup(TEXT("Runtime startup requires frozen Host definitions."));
		return;
	}

	TUniquePtr<FManagedLifecycle, FManagedLifecycleDeleter> CandidateLifecycle(new FManagedLifecycle(*this));
	TSharedPtr<IAngelscriptSourceProvider> BaseProvider = StartupRequest.SourceProvider.IsValid()
		? StartupRequest.SourceProvider
		: MakeShared<FAngelscriptDiskSourceProvider>();
	CandidateLifecycle->SourceProvider = !StartupRequest.InMemorySources.IsEmpty()
		? TSharedPtr<IAngelscriptSourceProvider>(
			MakeShared<FAngelscriptInMemorySourceProvider>(StartupRequest.InMemorySources, BaseProvider))
		: BaseProvider;

	asCScriptEngine* CandidateEngine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	if (!CandidateEngine)
	{
		FailStartup(TEXT("Could not create the owned native Engine."));
		return;
	}
	++NativeEngineCreateCount;

	const bool bRequestedFloat64 = GetDefault<UAngelscriptSettings>()->bScriptFloatIsFloat64;
	const bool bNativeFloat64 = CandidateEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
	if (bRequestedFloat64 != bNativeFloat64)
	{
		CandidateEngine->ShutDownAndRelease();
		++NativeEngineReleaseCount;
		FailStartup(TEXT("Requested script float setting does not match the immutable native Engine float profile."));
		return;
	}

	const asERegistrationResult Registered = CandidateEngine->InjectDefinitions(*Definitions);
	if (Registered != asERegistrationResult::Succeeded && Registered != asERegistrationResult::AlreadyRegistered)
	{
		CandidateEngine->ShutDownAndRelease();
		++NativeEngineReleaseCount;
		FailStartup(FString::Printf(TEXT("Host definition injection failed: %d"), int32(Registered)));
		return;
	}

	for (asCGlobalProperty* Global : Definitions->GetGlobals())
	{
		if (!Global || !Global->IsNativeDeclaration())
		{
			continue;
		}
		const auto Bound = CandidateEngine->BindGlobalStorage(Global->GetStableKey(), Global->GetRegisteredAddress());
		if (Bound != asEByteCodeLinkStatus::Succeeded)
		{
			CandidateEngine->ShutDownAndRelease();
			++NativeEngineReleaseCount;
			FailStartup(FString::Printf(
				TEXT("Host global binding failed for %s: %d"),
				UTF8_TO_TCHAR(Global->name.AddressOf()),
				int32(Bound)));
			return;
		}
	}

	Engine = CandidateEngine;
	ManagedLifecycle = MoveTemp(CandidateLifecycle);
	EngineState = EAngelscriptEngineState::HostReady;
	StartupFailureStage = EAngelscriptEngineState::Stopped;

	if (!StartupRequest.SourceRoots.IsEmpty() || !StartupRequest.InMemorySources.IsEmpty())
	{
		LoadInitialSources();
	}
}

void FAngelscriptEngine::LoadInitialSources()
{
	TGuardValue<bool> LoadingGuard(bLoadingInitialSources, true);
	EngineState = EAngelscriptEngineState::LoadingSources;

	IAngelscriptSourceProvider& Provider = *ManagedLifecycle->SourceProvider;
	TArray<FAngelscriptSource> Sources;
	if (!AngelscriptEngineLifecycle_Private::DiscoverRuntimeSources(
		StartupRequest.SourceRoots,
		Provider,
		Sources,
		StartupDiagnostic))
	{
		FailStartup(StartupDiagnostic);
		return;
	}

	DiscoveredSourceCount = Sources.Num();
	if (Sources.IsEmpty())
	{
		EngineState = EAngelscriptEngineState::HostReady;
		return;
	}

	if (!InitializeRuntimeSubsystems(StartupDiagnostic))
	{
		FailStartup(StartupDiagnostic);
		return;
	}

	Dependencies = FAngelscriptEngineDependencies::CreateDefault();
	Dependencies.SourceProvider = ManagedLifecycle->SourceProvider;
	AllScriptRoots.Reset();
	for (const FString& Root : StartupRequest.SourceRoots)
	{
		AllScriptRoots.Add(FAngelscriptSourceRoot::FromGameRoot(
			FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Root)));
	}
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	RuntimePublicationFailureForTesting = InjectedPublicationFailure;
#endif

	const bool bUseModuleCache = ResolveModuleCacheEnabled();
	const bool bStrictHashMode = UE::Angelscript::ModuleCache::FModuleCacheStore::IsStrictSourceHashMode(
		StartupRequest.bStrictCacheSourceHash);

	TOptional<UE::Angelscript::ModuleCache::FModuleCacheStoreConfig> PrebuiltStoreConfig;
	TOptional<UE::Angelscript::ModuleCache::FModuleCacheIndex> PreloadedIndex;
	if (bUseModuleCache)
	{
		UE::Angelscript::ModuleCache::FModuleCacheStoreConfig LocalConfig;
		FString ConfigDiag;
		if (BuildRuntimeModuleCacheStoreConfig(LocalConfig, ConfigDiag))
		{
			UE::Angelscript::ModuleCache::FModuleCacheStore Store(LocalConfig);
			PreloadedIndex.Emplace(Store.LoadMergedIndex());
			PrebuiltStoreConfig.Emplace(MoveTemp(LocalConfig));
		}
	}

	TMap<FString, FAngelscriptHash256> SourceHashes;
	TMap<FString, TPair<int64, int64>> SourceFileStats;
	int32 StatFastPathFiles = 0;
	int32 HashedFallbackFiles = 0;
	const double SourceHashStart = FPlatformTime::Seconds();
	if (!AngelscriptEngineLifecycle_Private::ResolveRuntimeSourceHashes(
		Sources,
		Provider,
		PreloadedIndex.GetPtrOrNull(),
		bStrictHashMode,
		SourceHashes,
		SourceFileStats,
		StatFastPathFiles,
		HashedFallbackFiles,
		StartupDiagnostic))
	{
		FailStartup(StartupDiagnostic);
		return;
	}
	const double SourceHashElapsedMs = (FPlatformTime::Seconds() - SourceHashStart) * 1000.0;

	bool bPublished = false;
	{
		FAngelscriptEngineScope Scope(*this);
		bPublished = [&]()
		{
			if (bUseModuleCache)
			{
				EngineState = EAngelscriptEngineState::Compiling;
				int32 CachedPublishedCount = 0;
				const bool bOk = CompileRuntimeModulesFromCacheAndSources(
					Sources,
					SourceHashes,
					SourceFileStats,
					PreloadedIndex.GetPtrOrNull(),
					PrebuiltStoreConfig.GetPtrOrNull(),
					Provider,
					StartupRequest.ScriptPackageName,
					[this]()
					{
						EngineState = EAngelscriptEngineState::Publishing;
					},
					StartupDiagnostic,
					CachedPublishedCount);
				LastModuleCacheStats.SourceHashMs = SourceHashElapsedMs;
				LastModuleCacheStats.StatFastPathFiles = StatFastPathFiles;
				LastModuleCacheStats.HashedFallbackFiles = HashedFallbackFiles;
				LastModuleCacheStats.bStrictHashMode = bStrictHashMode;
				if (bOk)
				{
					PublishedModuleCount = CachedPublishedCount;
					EngineState = EAngelscriptEngineState::Ready;
					return true;
				}
				return false;
			}

			EngineState = EAngelscriptEngineState::Preprocessing;
			TArray<FAngelscriptRawModuleBuildInput> RawInputs;
			RawInputs.Reserve(Sources.Num());
			for (const FAngelscriptSource& Source : Sources)
			{
				RawInputs.Add(FAngelscriptRawModuleBuildInput{ &Source, false });
			}
			TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
			FString ShellError;
			if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(RawInputs, &Provider, Modules, ShellError))
			{
				StartupDiagnostic = TEXT("Source load failed: ") + ShellError;
				return false;
			}

			EngineState = EAngelscriptEngineState::Compiling;
			if (!CompileRuntimeModules(
				Modules,
				StartupRequest.ScriptPackageName,
				[this]()
				{
					EngineState = EAngelscriptEngineState::Publishing;
				},
				StartupDiagnostic))
			{
				return false;
			}

			UpdateModuleDependencyIndex(Modules, {}, &Sources, &SourceHashes);
			PublishedModuleCount = Modules.Num();
			EngineState = EAngelscriptEngineState::Ready;
			return true;
		}();
	}

	if (!bPublished)
	{
		// Transparent fallback: if cached hits were involved in a failed startup, discard candidate state
		// and retry once with clean source compilation (without cache).
		if (bUseModuleCache && LastModuleCacheStats.TotalHits() > 0)
		{
			UE_LOG(Angelscript, Warning,
				TEXT("ModuleCache startup failed after %d cached hit(s) (%s); resetting candidate state and falling back cleanly to full source compilation."),
				LastModuleCacheStats.TotalHits(),
				*StartupDiagnostic);
			const TOptional<bool> SavedCacheOpt = StartupRequest.bEnableModuleCache;
			StartupRequest.bEnableModuleCache = false;
			StartupDiagnostic.Reset();
			ReleaseManagedEngineResources();
			PrepareHost();
			StartupRequest.bEnableModuleCache = SavedCacheOpt;
			return;
		}

		FailStartup(StartupDiagnostic);
		return;
	}

	ManagedLifecycle->PublishedSourceHashes = MoveTemp(SourceHashes);
	ManagedLifecycle->AttachObjectLifecycle();
	RebuildFunctionRouteSnapshot();
#if WITH_AS_DEBUGSERVER
	if (DebugServer != nullptr)
	{
		DebugServer->ReapplyBreakpoints();
	}
#endif
	if (JITCoordinator != nullptr)
	{
		JITCoordinator->ProcessRuntimeSafePoint(*this);
	}
	InitialGenerationReady.Broadcast();
}

void FAngelscriptEngine::NotifyEngineInitialized()
{
	check(IsInGameThread());
	// Engine readiness is a lifecycle fact even while a source candidate failed.
	if (EngineState != EAngelscriptEngineState::Stopped && EngineState != EAngelscriptEngineState::Stopping)
	{
		bEngineInitialized = true;
	}
}

void FAngelscriptEngine::NotifyEngineShutdown()
{
	bEngineInitialized = false;
	FlushPendingCacheWrites();
}

void FAngelscriptEngine::Stop()
{
	check(IsInGameThread());
	if (EngineState == EAngelscriptEngineState::Stopped || EngineState == EAngelscriptEngineState::Stopping)
	{
		return;
	}

	EngineState = EAngelscriptEngineState::Stopping;
	bEngineInitialized = false;
	PublishedModuleCount = 0;
	FlushPendingCacheWrites();
	Stopping.Broadcast();

	UPackage* StoppedPackage = GetPackageInstance();
	ReleaseManagedEngineResources();

	for (IAngelscriptRuntimeReloadService* Service :
		IModularFeatures::Get().GetModularFeatureImplementations<IAngelscriptRuntimeReloadService>(
			IAngelscriptRuntimeReloadService::GetFeatureName()))
	{
		if (Service)
		{
			Service->NotifyRuntimeStopped(StoppedPackage);
		}
	}

	StartupRequest.SourceProvider.Reset();
	EngineState = EAngelscriptEngineState::Stopped;
}

UClass* FAngelscriptEngine::FindScriptClass(const FString& Name) const
{
	if (!IsReady() || !Engine)
	{
		return nullptr;
	}
	auto Class = const_cast<FAngelscriptEngine*>(this)->GetClass(Name);
	return Class ? Class->Class : nullptr;
}

bool FAngelscriptEngine::CanReloadSources() const
{
	if (bLoadingInitialSources || (StartupRequest.SourceRoots.IsEmpty() && StartupRequest.InMemorySources.IsEmpty()))
	{
		return false;
	}
	if (IsReady() || EngineState == EAngelscriptEngineState::HostReady)
	{
		return true;
	}
	return EngineState == EAngelscriptEngineState::Failed
		&& StartupFailureStage >= EAngelscriptEngineState::LoadingSources
		&& StartupFailureStage <= EAngelscriptEngineState::Publishing;
}

EAngelscriptSourceReloadResult FAngelscriptEngine::ReloadSources(EAngelscriptSourceReloadMode Mode)
{
	check(IsInGameThread());
	if (!CanReloadSources())
	{
		return EAngelscriptSourceReloadResult::NotReady;
	}

	if (EngineState == EAngelscriptEngineState::HostReady || EngineState == EAngelscriptEngineState::Failed)
	{
		StartupDiagnostic.Reset();
		// Empty startup retains its prepared SDK. A failed source candidate was
		// already released, so rebuild through the same frozen Host path.
		if (EngineState == EAngelscriptEngineState::Failed)
		{
			PrepareHost();
		}
		else
		{
			LoadInitialSources();
		}
		if (IsReady())
		{
			return EAngelscriptSourceReloadResult::Applied;
		}
		if (EngineState == EAngelscriptEngineState::Failed)
		{
			return EAngelscriptSourceReloadResult::Failed;
		}
		return EAngelscriptSourceReloadResult::NoChanges;
	}

	if (!IsReady() || !Engine || !ManagedLifecycle || ManagedLifecycle->bReloadingSources)
	{
		return EAngelscriptSourceReloadResult::NotReady;
	}

	// Reload only between script invocations. Never mutate the current VM stack.
	if (asIScriptContext* Active = asGetActiveContext(); Active && Active->GetEngine() == Engine)
	{
		return EAngelscriptSourceReloadResult::NotReady;
	}

	TGuardValue<bool> ReloadGuard(ManagedLifecycle->bReloadingSources, true);
	StartupDiagnostic.Reset();

	IAngelscriptSourceProvider& Provider = *ManagedLifecycle->SourceProvider;
	TArray<FAngelscriptSource> Sources;
	TMap<FString, FAngelscriptHash256> Hashes;
	TMap<FString, TPair<int64, int64>> ReloadFileStats;
	if (!AngelscriptEngineLifecycle_Private::ReadRuntimeSources(
		StartupRequest.SourceRoots,
		Provider,
		Sources,
		Hashes,
		StartupDiagnostic,
		&ReloadFileStats))
	{
		return EAngelscriptSourceReloadResult::Failed;
	}

	if (Hashes.OrderIndependentCompareEqual(ManagedLifecycle->PublishedSourceHashes))
	{
		Diagnostics.Reset();
		return EAngelscriptSourceReloadResult::NoChanges;
	}

	FAngelscriptEngineScope Scope(*this);
	Diagnostics.Reset();

	using namespace UE::Angelscript::ModuleCache;
	const TMap<FString, FModuleSourceGroup> CurrentGroups =
		FModuleCachePlanner::GroupSourcesByModule(Sources, Hashes, &ReloadFileStats);

	const auto CurrentActiveModules = GetActiveModules();
	TMap<FString, TSharedRef<FAngelscriptModuleDesc>> ActiveByName;
	ActiveByName.Reserve(CurrentActiveModules.Num());
	for (const TSharedRef<FAngelscriptModuleDesc>& ActiveMod : CurrentActiveModules)
	{
		ActiveByName.Add(ActiveMod->ModuleName, ActiveMod);
	}

	TArray<FString> RemovedModules;
	TSet<FString> RemovedModuleSet;
	for (const auto& Module : CurrentActiveModules)
	{
		bool bAnySourcePresent = false;
		for (const auto& Section : Module->Code)
		{
			bAnySourcePresent |= Hashes.Contains(
				AngelscriptEngineLifecycle_Private::RuntimeSourceKey(Section.AbsoluteFilename, Section.VirtualPath));
		}
		if (!bAnySourcePresent)
		{
			RemovedModules.Add(Module->ModuleName);
			RemovedModuleSet.Add(Module->ModuleName);
		}
	}

	TSet<FString> AddedModules;
	TSet<FString> DirectChangedModules;
	for (const TPair<FString, FModuleSourceGroup>& GroupPair : CurrentGroups)
	{
		const FString& ModName = GroupPair.Key;
		const TSharedRef<FAngelscriptModuleDesc>* ExistingMod = ActiveByName.Find(ModName);
		if (!ExistingMod)
		{
			AddedModules.Add(ModName);
			DirectChangedModules.Add(ModName);
			continue;
		}
		bool bChanged = (*ExistingMod)->Code.Num() != GroupPair.Value.SourceIndices.Num();
		if (!bChanged)
		{
			for (int32 SrcIdx : GroupPair.Value.SourceIndices)
			{
				const FAngelscriptSource& Src = Sources[SrcIdx];
				const FString Key = AngelscriptEngineLifecycle_Private::RuntimeSourceKey(Src.AbsoluteFilename, Src.VirtualPath.ToString());
				const FAngelscriptHash256* NewHash = Hashes.Find(Key);
				const FAngelscriptHash256* OldHash = ManagedLifecycle->PublishedSourceHashes.Find(Key);
				if (!NewHash || !OldHash || !(*NewHash == *OldHash))
				{
					bChanged = true;
					break;
				}
			}
		}
		if (bChanged)
		{
			DirectChangedModules.Add(ModName);
		}
	}

	// Adding/removing files needs the editor's complete structural transaction.
	// Keep every active module available until that transaction is permitted.
	const bool bSameModuleSet = RemovedModules.IsEmpty() && AddedModules.IsEmpty();
	if (!bSameModuleSet && Mode == EAngelscriptSourceReloadMode::Compatible)
	{
		StartupDiagnostic = TEXT("Source file additions or removals require an editor structural reload.");
		return EAngelscriptSourceReloadResult::RequiresStructuralReload;
	}

	bool bUseIncrementalDependencyReload = !ModuleDependencyIndex.IsEmpty();
	if (bUseIncrementalDependencyReload)
	{
		for (const auto& ActiveMod : CurrentActiveModules)
		{
			if (!DirectChangedModules.Contains(ActiveMod->ModuleName)
				&& !RemovedModuleSet.Contains(ActiveMod->ModuleName)
				&& ModuleDependencyIndex.FindHeader(ActiveMod->ModuleName) == nullptr)
			{
				bUseIncrementalDependencyReload = false;
				break;
			}
		}
	}

	TSet<FString> InitialReloadModuleNames;
	if (bUseIncrementalDependencyReload)
	{
		InitialReloadModuleNames = DirectChangedModules;
		if (!RemovedModules.IsEmpty())
		{
			TSet<FString> DeletedTopLevelNames;
			for (const FString& Removed : RemovedModules)
			{
				if (const FModuleCacheHeader* OldHeader = ModuleDependencyIndex.FindHeader(Removed))
				{
					const TArray<FString> EmptyNew;
					DeletedTopLevelNames.Append(
						FModuleCachePlanner::ComputeDeltaTopLevelNames(OldHeader->TopLevelSymbolNames, EmptyNew));
				}
				if (const TSet<FString>* Consumers = ModuleDependencyIndex.FindDirectConsumers(Removed))
				{
					for (const FString& Consumer : *Consumers)
					{
						if (!RemovedModuleSet.Contains(Consumer))
						{
							InitialReloadModuleNames.Add(Consumer);
						}
					}
				}
			}
			if (!DeletedTopLevelNames.IsEmpty())
			{
				for (const TPair<FString, FModuleCacheHeader>& Pair : ModuleDependencyIndex.GetAllHeaders())
				{
					if (!RemovedModuleSet.Contains(Pair.Key)
						&& !InitialReloadModuleNames.Contains(Pair.Key)
						&& FModuleCachePlanner::HasNameShadowingRisk(Pair.Value, DeletedTopLevelNames))
					{
						InitialReloadModuleNames.Add(Pair.Key);
					}
				}
			}
		}
	}

	const FAngelscriptPreprocessorContext PreprocessorContext =
		FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
	TArray<FAngelscriptRawModuleBuildInput> RawInputs;
	TArray<FAngelscriptSource> DeletedSources;
	if (bUseIncrementalDependencyReload)
	{
		for (const FString& ModName : InitialReloadModuleNames)
		{
			if (const FModuleSourceGroup* Group = CurrentGroups.Find(ModName))
			{
				for (int32 SrcIdx : Group->SourceIndices)
				{
					RawInputs.Add(FAngelscriptRawModuleBuildInput{ &Sources[SrcIdx], false });
				}
			}
		}
	}
	else
	{
		RawInputs.Reserve(Sources.Num());
		for (const FAngelscriptSource& Source : Sources)
		{
			RawInputs.Add(FAngelscriptRawModuleBuildInput{ &Source, false });
		}
	}

	if (Mode == EAngelscriptSourceReloadMode::Structural)
	{
		// Compile deleted files as empty candidates first, so dependent modules
		// are checked before retiring their old types and execution routes.
		for (const FString& RemovedName : RemovedModules)
		{
			if (const TSharedRef<FAngelscriptModuleDesc>* ModulePtr = ActiveByName.Find(RemovedName))
			{
				for (const auto& Section : (*ModulePtr)->Code)
				{
					FAngelscriptSource Deleted = FAngelscriptSource::FromGameFile(Section.RelativeFilename, Section.AbsoluteFilename);
					Deleted.ModuleName = (*ModulePtr)->ModuleName;
					if (!Section.VirtualPath.IsEmpty())
					{
						FAngelscriptVirtualPath::TryParse(Section.VirtualPath, Deleted.VirtualPath);
					}
					DeletedSources.Add(MoveTemp(Deleted));
				}
			}
		}
		for (const FAngelscriptSource& Deleted : DeletedSources)
		{
			RawInputs.Add(FAngelscriptRawModuleBuildInput{ &Deleted, true });
		}
	}

	TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
	FString ReloadShellError;
	if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
		RawInputs, &Provider, Modules, ReloadShellError, &PreprocessorContext))
	{
		StartupDiagnostic = TEXT("Source reload failed loading sources: ") + ReloadShellError;
		return EAngelscriptSourceReloadResult::Failed;
	}

	TUniquePtr<IAngelscriptRuntimeReloadSession> EditorReload;
	if (Mode == EAngelscriptSourceReloadMode::Structural)
	{
#if WITH_EDITOR
		auto Services = IModularFeatures::Get().GetModularFeatureImplementations<IAngelscriptRuntimeReloadService>(
			IAngelscriptRuntimeReloadService::GetFeatureName());
		if (Services.Num() != 1)
		{
			StartupDiagnostic = TEXT("Structural reload requires one available Angelscript Editor reload service.");
			return EAngelscriptSourceReloadResult::RequiresStructuralReload;
		}
		EditorReload = Services[0]->BeginReload(*this, StartupDiagnostic);
		if (!EditorReload)
		{
			return EAngelscriptSourceReloadResult::RequiresStructuralReload;
		}
#else
		StartupDiagnostic = TEXT("Structural source reload is available only in the Editor.");
		return EAngelscriptSourceReloadResult::RequiresStructuralReload;
#endif
	}

	FAngelscriptCompileOptions Options;
	Options.bRejectStructuralChanges = Mode == EAngelscriptSourceReloadMode::Compatible;
	Options.RemovedModuleNames = RemovedModuleSet;
	if (bUseIncrementalDependencyReload)
	{
		Options.ExpandDependentModules =
			[&Provider, &Sources, &CurrentGroups, PreprocessorContext](
				const TSet<FString>& ModuleNames,
				TArray<TSharedRef<FAngelscriptModuleDesc>>& OutModules) -> bool
			{
				TArray<FAngelscriptRawModuleBuildInput> DepInputs;
				for (const FString& ModName : ModuleNames)
				{
					if (const FModuleSourceGroup* Group = CurrentGroups.Find(ModName))
					{
						for (int32 SrcIdx : Group->SourceIndices)
						{
							DepInputs.Add(FAngelscriptRawModuleBuildInput{ &Sources[SrcIdx], false });
						}
					}
				}
				FString DepShellError;
				return FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
					DepInputs, &Provider, OutModules, DepShellError, &PreprocessorContext);
			};
	}
	TArray<TSharedRef<FAngelscriptModuleDesc>> Compiled;
	TGuardValue<bool> HotReloadGuard(bIsHotReloading, true);
	PendingReloadCacheCaptures.Reset();
	TGuardValue<bool> CaptureCacheGuard(bCaptureModuleCacheArtifactsDuringReload,
		ResolveModuleCacheEnabled() && StartupRequest.bAllowCacheWrites);
	const ECompileType CompileType = Mode == EAngelscriptSourceReloadMode::Structural
		? ECompileType::FullReload
		: ECompileType::SoftReloadOnly;
	const ECompileResult Result = CompileModules(CompileType, Modules, Compiled, Options);
	if (Result != ECompileResult::FullyHandled)
	{
		PendingReloadCacheCaptures.Reset();
		StartupDiagnostic = FormatDiagnostics();
		if (StartupDiagnostic.IsEmpty())
		{
			StartupDiagnostic = TEXT("Runtime source reload did not apply the complete candidate.");
		}
		return Result == ECompileResult::ErrorNeedFullReload
			? EAngelscriptSourceReloadResult::RequiresStructuralReload
			: EAngelscriptSourceReloadResult::Failed;
	}

	for (const FString& Module : RemovedModules)
	{
		DiscardModule(*Module);
	}
	UpdateModuleDependencyIndex(Compiled, RemovedModules, &Sources, &Hashes);
	PersistReloadedModulesToCache(Sources, Hashes, Compiled, RemovedModules);
	ManagedLifecycle->PublishedSourceHashes = MoveTemp(Hashes);
	DiscoveredSourceCount = Sources.Num();
	PublishedModuleCount = GetActiveModules().Num();
	PreviouslyFailedReloadFiles.Reset();
	QueuedFullReloadFiles.Reset();
	RebuildFunctionRouteSnapshot();
#if WITH_AS_DEBUGSERVER
	if (DebugServer != nullptr)
	{
		DebugServer->ReapplyBreakpoints();
	}
#endif
	if (JITCoordinator != nullptr)
	{
		JITCoordinator->ProcessRuntimeSafePoint(*this);
	}
	return EAngelscriptSourceReloadResult::Applied;
}

TArray<FAngelscriptEngine*> GAngelscriptEngineContextStack;
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
static thread_local int32 GAngelscriptEngineResolutionSuppressionDepthForTesting = 0;
#endif
int32 GAngelscriptPackageRefCount = 0;

UObject* GAmbientWorldContext = nullptr;
class asCThreadLocalData* FAngelscriptEngine::GameThreadTLD = nullptr;
thread_local FAngelscriptContextPool GAngelscriptContextPool;

bool PrepareAngelscriptContextWithLog(asIScriptContext* Context, asIScriptFunction* ScriptFunction, const TCHAR* Callsite)
{
	check(Context != nullptr);
	check(ScriptFunction != nullptr);

	const int32 PrepareResult = Context->Prepare(ScriptFunction);
	if (PrepareResult >= 0)
	{
		return true;
	}

	UE_LOG(
		Angelscript,
		Error,
		TEXT("Failed to prepare Angelscript context for '%s' using '%s' (Result=%d, ContextEngine=%p, FunctionEngine=%p)."),
		Callsite != nullptr ? Callsite : TEXT("<unknown>"),
		ANSI_TO_TCHAR(ScriptFunction->GetDeclaration(true, true, false, true)),
		PrepareResult,
		Context->GetEngine(),
		ScriptFunction->GetEngine());
	return false;
}

bool FAngelscriptEngine::CanCastScriptObjectToUnrealInterface(asITypeInfo* RuntimeType, asITypeInfo* TargetType, void* ObjectPtr)
{
	if (RuntimeType == nullptr || TargetType == nullptr || ObjectPtr == nullptr)
	{
		return false;
	}

	UClass* TargetClass = reinterpret_cast<UClass*>(TargetType->GetUserData());
	if (TargetClass == nullptr || !TargetClass->HasAnyClassFlags(CLASS_Interface))
	{
		return false;
	}

	UObject* Object = reinterpret_cast<UObject*>(ObjectPtr);
	UClass* ObjectClass = Object != nullptr ? Object->GetClass() : nullptr;
	const bool bImplementsInterface = ObjectClass != nullptr && ObjectClass->ImplementsInterface(TargetClass);
	UE_LOG(
		Angelscript,
		Display,
		TEXT("QuickScriptInterfaceCast runtimeType=%hs targetType=%hs targetClass=%s objectClass=%s implements=%s"),
		RuntimeType->GetName(),
		TargetType->GetName(),
		*TargetClass->GetName(),
		ObjectClass != nullptr ? *ObjectClass->GetName() : TEXT("<null>"),
		bImplementsInterface ? TEXT("true") : TEXT("false"));
	return bImplementsInterface;
}


static asCContext* TryTakeContextFromPool(TArray<asCContext*>& Pool, asIScriptEngine* DesiredScriptEngine)
{
	if (Pool.Num() == 0)
	{
		return nullptr;
	}

	if (DesiredScriptEngine == nullptr)
	{
		return Pool.Pop(EAllowShrinking::No);
	}

	for (int32 Index = Pool.Num() - 1; Index >= 0; --Index)
	{
		asCContext* Candidate = Pool[Index];
		if (Candidate != nullptr && Candidate->GetEngine() == DesiredScriptEngine)
		{
			Pool.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			return Candidate;
		}
	}

	return nullptr;
}

void ReleaseContextsForScriptEngine(TArray<asCContext*>& Pool, asIScriptEngine* ScriptEngine)
{
	if (ScriptEngine == nullptr)
	{
		return;
	}

	for (int32 Index = Pool.Num() - 1; Index >= 0; --Index)
	{
		asCContext* Context = Pool[Index];
		if (Context == nullptr || Context->GetEngine() != ScriptEngine)
		{
			continue;
		}

		check(Context->GetState() != asEXECUTION_ACTIVE);
		check(Context->GetState() != asEXECUTION_SUSPENDED);
		Context->Unprepare();
		Context->Release();
		Pool.RemoveAtSwap(Index, 1, EAllowShrinking::No);
	}
}

void ReleaseAllContextsInPool(TArray<asCContext*>& Pool)
{
	for (asCContext* Context : Pool)
	{
		if (Context == nullptr)
		{
			continue;
		}

		check(Context->GetState() != asEXECUTION_ACTIVE);
		check(Context->GetState() != asEXECUTION_SUSPENDED);
		if (Context->GetState() != asEXECUTION_UNINITIALIZED)
		{
			check(Context->Unprepare() >= 0);
		}
		Context->Release();
	}

	Pool.Empty();
}

static asCContext* CreateConfiguredContext(asIScriptEngine* ScriptEngine)
{
	check(ScriptEngine != nullptr);

	auto* Context = static_cast<asCContext*>(ScriptEngine->CreateContext());
	Context->SetExceptionCallback(asFUNCTIONPR(LogAngelscriptException, (asIScriptContext*), void), 0, asCALL_CDECL);
#if WITH_AS_DEBUGVALUES || WITH_AS_DEBUGSERVER
	Context->SetLineCallback(AngelscriptLineCallback);
	Context->SetStackPopCallback(AngelscriptStackPopCallback);
#endif
#if WITH_EDITOR
	if (!IsRunningCommandlet())
	{
		Context->SetLoopDetectionCallback(AngelscriptLoopDetectionCallback);
	}
#elif !UE_BUILD_TEST && !UE_BUILD_SHIPPING
	Context->SetLoopDetectionCallback(AngelscriptLoopDetectionCallback);
#endif
	return Context;
}

static void ResetContextForPooling(asCContext* Context)
{
	check(Context != nullptr);
	check(Context->GetState() != asEXECUTION_ACTIVE);
	check(Context->GetState() != asEXECUTION_SUSPENDED);
	check(Context->Unprepare() >= 0);
}

void SetAmbientWorldContext(UObject* NewWorldContext)
{
	if (NewWorldContext != nullptr && !NewWorldContext->IsValidLowLevelFast(false))
	{
		NewWorldContext = nullptr;
	}

	*(UObject* volatile*)&GAmbientWorldContext = NewWorldContext;
	check(FAngelscriptEngine::CanUseGameThreadData());

#if WITH_EDITOR
	extern ANGELSCRIPTRUNTIME_API void SetAngelscriptWorldContextAvailable(bool bAvailable);
	SetAngelscriptWorldContextAvailable(
		(NewWorldContext != nullptr)
		&& !NewWorldContext->HasAnyFlags(RF_ArchetypeObject | RF_ClassDefaultObject)
		&& (NewWorldContext->GetWorld() != nullptr));
#endif
}

void SyncAmbientWorldContextFromCurrentEngine()
{
	if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
	{
		SetAmbientWorldContext(CurrentEngine->GetCurrentWorldContextObject());
		return;
	}

	SetAmbientWorldContext(nullptr);
}

UObject* FAngelscriptEngine::GetAmbientWorldContext()
{
	return GAmbientWorldContext;
}

bool FAngelscriptEngine::IsSimulatingCookedForCurrentContext()
{
	if (FAngelscriptEngine* Eng = TryGetCurrentEngine()) return Eng->bSimulateCooked;
	return false;
}

bool FAngelscriptEngine::IsTestingErrorsForCurrentContext()
{
	if (FAngelscriptEngine* Eng = TryGetCurrentEngine()) return Eng->bTestErrors;
	return false;
}

bool FAngelscriptEngine::IsHotReloadingForCurrentContext()
{
	if (FAngelscriptEngine* Eng = TryGetCurrentEngine()) return Eng->bIsHotReloading;
	return false;
}

bool FAngelscriptEngine::IsForcingPreprocessEditorCodeForCurrentContext()
{
	if (FAngelscriptEngine* Eng = TryGetCurrentEngine()) return Eng->bForcePreprocessEditorCode;
	return false;
}


void FAngelscriptEngineContextStack::Push(FAngelscriptEngine* Engine)
{
	if (Engine != nullptr)
	{
		GAngelscriptEngineContextStack.Add(Engine);
	}
}

void FAngelscriptEngineContextStack::Pop(FAngelscriptEngine* Engine)
{
	if (Engine == nullptr || GAngelscriptEngineContextStack.Num() == 0)
	{
		return;
	}

	ensureAlwaysMsgf(GAngelscriptEngineContextStack.Last() == Engine, TEXT("Angelscript engine context stack pop order mismatch."));
	if (GAngelscriptEngineContextStack.Last() == Engine)
	{
		GAngelscriptEngineContextStack.Pop();
	}
}

FAngelscriptEngine* FAngelscriptEngineContextStack::Peek()
{
	return GAngelscriptEngineContextStack.Num() > 0 ? GAngelscriptEngineContextStack.Last() : nullptr;
}

bool FAngelscriptEngineContextStack::IsEmpty()
{
	return GAngelscriptEngineContextStack.Num() == 0;
}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
TArray<FAngelscriptEngine*> FAngelscriptEngineContextStack::SnapshotAndClear()
{
	TArray<FAngelscriptEngine*> Saved = MoveTemp(GAngelscriptEngineContextStack);
	GAngelscriptEngineContextStack.Empty();
	return Saved;
}

void FAngelscriptEngineContextStack::RestoreSnapshot(TArray<FAngelscriptEngine*>&& SavedStack)
{
	GAngelscriptEngineContextStack = MoveTemp(SavedStack);
}

void FAngelscriptEngineContextStack::PushEngineResolutionSuppressionForTesting()
{
	++GAngelscriptEngineResolutionSuppressionDepthForTesting;
}

void FAngelscriptEngineContextStack::PopEngineResolutionSuppressionForTesting()
{
	checkf(GAngelscriptEngineResolutionSuppressionDepthForTesting > 0,
		TEXT("Angelscript engine-resolution suppression scope underflow."));
	--GAngelscriptEngineResolutionSuppressionDepthForTesting;
}

bool FAngelscriptEngineContextStack::IsEngineResolutionSuppressedForTesting()
{
	return GAngelscriptEngineResolutionSuppressionDepthForTesting > 0;
}

FScopedAngelscriptEngineResolutionSuppressionForTesting::FScopedAngelscriptEngineResolutionSuppressionForTesting()
{
	FAngelscriptEngineContextStack::PushEngineResolutionSuppressionForTesting();
}

FScopedAngelscriptEngineResolutionSuppressionForTesting::~FScopedAngelscriptEngineResolutionSuppressionForTesting()
{
	FAngelscriptEngineContextStack::PopEngineResolutionSuppressionForTesting();
}
#endif

FAngelscriptEngineScope::FAngelscriptEngineScope(FAngelscriptEngine& InEngine, UObject* InWorldContext)
	: Engine(&InEngine)
{
	PreviousEngineWorldContext = InEngine.WorldContextObject;
	FAngelscriptEngineContextStack::Push(Engine);
	UE_LOG(Angelscript, VeryVerbose, TEXT("[EngineScope] Push engine=%p stackDepth=%d worldCtx=%s"),
		Engine, GAngelscriptEngineContextStack.Num(),
		InWorldContext ? *InWorldContext->GetName() : TEXT("none"));
	if (InWorldContext != nullptr)
	{
		PreviousWorldContext = GAmbientWorldContext;
		InEngine.WorldContextObject = InWorldContext;
		SetAmbientWorldContext(InWorldContext);
		bChangedWorldContext = true;
	}
	else
	{
		SyncAmbientWorldContextFromCurrentEngine();
	}
}

FAngelscriptEngineScope::~FAngelscriptEngineScope()
{
	Reset();
}

FAngelscriptEngineScope::FAngelscriptEngineScope(FAngelscriptEngineScope&& Other) noexcept
	: Engine(Other.Engine)
	, PreviousWorldContext(Other.PreviousWorldContext)
	, PreviousEngineWorldContext(Other.PreviousEngineWorldContext)
	, bChangedWorldContext(Other.bChangedWorldContext)
{
	Other.Engine = nullptr;
	Other.PreviousWorldContext = nullptr;
	Other.PreviousEngineWorldContext = nullptr;
	Other.bChangedWorldContext = false;
}

FAngelscriptEngineScope& FAngelscriptEngineScope::operator=(FAngelscriptEngineScope&& Other) noexcept
{
	if (this != &Other)
	{
		Reset();
		Engine = Other.Engine;
		PreviousWorldContext = Other.PreviousWorldContext;
		PreviousEngineWorldContext = Other.PreviousEngineWorldContext;
		bChangedWorldContext = Other.bChangedWorldContext;
		Other.Engine = nullptr;
		Other.PreviousWorldContext = nullptr;
		Other.PreviousEngineWorldContext = nullptr;
		Other.bChangedWorldContext = false;
	}
	return *this;
}

void FAngelscriptEngineScope::Reset()
{
	if (Engine == nullptr)
	{
		return;
	}

	UE_LOG(Angelscript, VeryVerbose, TEXT("[EngineScope] Pop engine=%p stackDepthBefore=%d"),
		Engine, GAngelscriptEngineContextStack.Num());

	if (bChangedWorldContext)
	{
		Engine->WorldContextObject = PreviousEngineWorldContext;
	}

	FAngelscriptEngineContextStack::Pop(Engine);
	SyncAmbientWorldContextFromCurrentEngine();
	Engine = nullptr;
	PreviousWorldContext = nullptr;
	PreviousEngineWorldContext = nullptr;
	bChangedWorldContext = false;
}

FAngelscriptEngineConfig FAngelscriptEngineConfig::FromCurrentProcess()
{
	FAngelscriptEngineConfig Config;
	auto AddJITConfigurationError = [&Config](const FString& Error)
	{
		if (!Config.JITConfigurationError.IsEmpty())
		{
			Config.JITConfigurationError += TEXT("; ");
		}
		Config.JITConfigurationError += Error;
	};
	FString JITMode;
	if (FParse::Value(FCommandLine::Get(), TEXT("-as-jit-mode="), JITMode)
		&& !FAngelscriptJITConfiguration::TryParseExecutionMode(
			JITMode, Config.JITExecutionMode))
	{
		Config.bJITExecutionModeValid = false;
		Config.bRuntimeJITConfigurationValid = false;
		Config.JITExecutionMode = EAngelscriptJITExecutionMode::VMOnly;
		AddJITConfigurationError(FString::Printf(
			TEXT("Unknown JIT execution mode '%s'"), *JITMode));
	}
	FString RuntimeBackend;
	if (FParse::Value(
		FCommandLine::Get(),
		TEXT("-as-runtime-jit-backend="),
		RuntimeBackend)
		&& !RuntimeBackend.Equals(TEXT("none"), ESearchCase::IgnoreCase)
		&& !FAngelscriptRuntimeJITBackendId::TryParse(
			RuntimeBackend, Config.RuntimeJITBackend))
	{
		Config.bRuntimeJITConfigurationValid = false;
		AddJITConfigurationError(FString::Printf(
			TEXT("Invalid Runtime JIT BackendId '%s'"), *RuntimeBackend));
	}
	FString RuntimeCompilePolicy;
	if (FParse::Value(
		FCommandLine::Get(),
		TEXT("-as-runtime-jit-compile="),
		RuntimeCompilePolicy)
		&& !FAngelscriptJITConfiguration::TryParseCompilePolicy(
			RuntimeCompilePolicy, Config.RuntimeJITCompilePolicy))
	{
		Config.bRuntimeJITConfigurationValid = false;
		AddJITConfigurationError(FString::Printf(
			TEXT("Unknown Runtime JIT compile policy '%s'"),
			*RuntimeCompilePolicy));
	}
	Config.bForceThreadedInitialize = FParse::Param(FCommandLine::Get(), TEXT("as-force-threaded-initialize"));
	Config.bSkipThreadedInitialize = FParse::Param(FCommandLine::Get(), TEXT("as-skip-threaded-initialize"));
	Config.bSimulateCooked = FParse::Param(FCommandLine::Get(), TEXT("as-simulate-cooked"));
	Config.bTestErrors = FParse::Param(FCommandLine::Get(), TEXT("as-test-errors"));
	Config.bForcePreprocessEditorCode = FParse::Param(FCommandLine::Get(), TEXT("as-force-preprocess-editor-code"));
	Config.bDevelopmentMode = FParse::Param(FCommandLine::Get(), TEXT("as-development-mode"));
	Config.bUseCanonicalStagedCompiler = FParse::Param(
		FCommandLine::Get(), TEXT("as-canonical-staged-compiler"));
	Config.bSkipWriteBindDB = FParse::Param(FCommandLine::Get(), TEXT("as-skip-write-bind-db"));
	Config.bWriteBindDB = FParse::Param(FCommandLine::Get(), TEXT("as-write-bind-db"));
	Config.bExitOnError = FParse::Param(FCommandLine::Get(), TEXT("as-exit-on-error"));
	Config.bDumpDocumentation = FParse::Param(FCommandLine::Get(), TEXT("dump-as-doc"));
	FParse::Value(FCommandLine::Get(), TEXT("-asdebugport="), Config.DebugServerPort);
#if WITH_EDITOR
	Config.bIsEditor = GIsEditor;
#else
	Config.bIsEditor = false;
#endif
	Config.bRunningCommandlet = IsRunningCommandlet();
	Config.bIsUnattended = FApp::IsUnattended();
	return Config;
}


FAngelscriptEngineDependencies FAngelscriptEngineDependencies::CreateDefault()
{
	FAngelscriptEngineDependencies Dependencies;
	Dependencies.GetProjectDir = []()
	{
		return FPaths::ProjectDir();
	};
	Dependencies.ConvertRelativePathToFull = [](const FString& Path)
	{
		return FPaths::ConvertRelativePathToFull(Path);
	};
	Dependencies.DirectoryExists = [](const FString& Path)
	{
		return IFileManager::Get().DirectoryExists(*Path);
	};
	Dependencies.MakeDirectory = [](const FString& Path, bool bTree)
	{
		return IFileManager::Get().MakeDirectory(*Path, bTree);
	};
	Dependencies.GetEnabledPluginScriptRoots = []()
	{
		TArray<FString> ScriptRoots;
		for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetEnabledPluginsWithContent())
		{
			ScriptRoots.Add(Plugin->GetBaseDir() / TEXT("Script"));
		}
		return ScriptRoots;
	};
	Dependencies.GetEnabledPluginScriptRootDescriptors = []()
	{
		TArray<FAngelscriptPluginScriptRoot> ScriptRoots;
		for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetEnabledPluginsWithContent())
		{
			FAngelscriptPluginScriptRoot& ScriptRoot = ScriptRoots.AddDefaulted_GetRef();
			ScriptRoot.PluginName = Plugin->GetName();
			ScriptRoot.ScriptRoot = Plugin->GetBaseDir() / TEXT("Script");
		}
		return ScriptRoots;
	};
	Dependencies.SourceProvider = MakeShared<FAngelscriptDiskSourceProvider>();
	Dependencies.HandleStartupCompileFailureExit =
		[](const FAngelscriptStartupCompileFailureExitRequest& Request)
		{
			GIsCriticalError = true;
			FPlatformMisc::RequestExitWithStatus(
				Request.bForce,
				Request.Status);
		};
	return Dependencies;
}


UPackage* FAngelscriptEngine::GetPackage()
{
	FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine();
	if (UNLIKELY(CurrentEngine == nullptr))
	{
		UE_LOG(Angelscript, Error, TEXT("[EngineResolve] GetPackage() failed: no engine available. contextStack=%d. "
			"Likely missing FAngelscriptEngineScope in the calling context."),
			GAngelscriptEngineContextStack.Num());
	}
	checkf(CurrentEngine != nullptr, TEXT("Attempted to access the Angelscript package before an engine was available."));
	return CurrentEngine->AngelscriptPackage;
}


namespace AngelscriptEngineHostTypes_Private
{
	struct FHostScriptObjectType final : FAngelscriptType
	{
		virtual FString GetAngelscriptTypeName() const override
		{
			return TEXT("UObject");
		}

		virtual FString GetAngelscriptTypeName(const FAngelscriptTypeUsage& Usage) const override
		{
			if (Usage.ScriptClass != nullptr)
			{
				return ANSI_TO_TCHAR(Usage.ScriptClass->GetName());
			}
			return TEXT("UObject");
		}

		virtual UClass* GetClass(const FAngelscriptTypeUsage&) const override
		{
			return UObject::StaticClass();
		}

		bool CanCreateProperty(const FAngelscriptTypeUsage& Usage) const override
		{
			return Usage.ScriptClass != nullptr;
		}

		FProperty* CreateProperty(const FAngelscriptTypeUsage& Usage, const FPropertyParams& Params) const override
		{
			auto* Property = new FObjectProperty(Params.Outer, Params.PropertyName);
			UClass* PropertyClass = UObject::StaticClass();
			if (Usage.ScriptClass != nullptr)
			{
				if (void* UserData = Usage.ScriptClass->GetUserData())
				{
					if (reinterpret_cast<UPTRINT>(UserData) > 0xFFFF)
					{
						if (UClass* AsClass = Cast<UClass>(static_cast<UObject*>(UserData)))
						{
							PropertyClass = AsClass;
						}
					}
				}
			}
			Property->PropertyClass = PropertyClass;
			return Property;
		}
	};

	void SeedHostScriptObjectType(FAngelscriptTypeDatabase& Database, bool bHasNativeUObject)
	{
		if (!Database.ScriptObjectType.IsValid())
		{
			Database.ScriptObjectType = MakeShared<FHostScriptObjectType>();
		}
		if (!bHasNativeUObject && !Database.TypesByAngelscriptName.Contains(TEXT("UObject")))
		{
			FAngelscriptType::Register(Database, Database.ScriptObjectType.ToSharedRef());
		}
		if (!Database.TypesByAngelscriptName.Contains(TEXT("FName")))
		{
			FAngelscriptType::Register(Database, MakeShared<FNameType>());
		}
	}

	void SeedHostScriptDelegateTypes(FAngelscriptTypeDatabase& Database, FAngelscriptBindDatabase& BindDatabase)
	{
		if (!Database.ScriptDelegateType.IsValid())
		{
			Database.ScriptDelegateType = MakeShared<FScriptDelegateType>(BindDatabase);
		}
		if (!Database.ScriptMulticastDelegateType.IsValid())
		{
			Database.ScriptMulticastDelegateType = MakeShared<FMulticastScriptDelegateType>(BindDatabase);
		}
	}
}
using namespace AngelscriptEngineHostTypes_Private;

namespace AngelscriptEngineRuntimeHelpers_Private
{
#if WITH_METADATA
	void RehashRuntimePackageMetadata(UPackage& Package)
	{
		// UE remaps path keys in place during Rename; rebuild their hash buckets.
		auto& ObjectMetadata = Package.GetMetaData().ObjectMetaDataMap;
		auto RemappedMetadata = MoveTemp(ObjectMetadata);
		ObjectMetadata.Reserve(RemappedMetadata.Num());
		for (auto& Entry : RemappedMetadata)
		{
			ObjectMetadata.Add(Entry.Key, MoveTemp(Entry.Value));
		}
	}
#endif

	void CaptureRuntimeCompilerMessage(asSMessageInfo* Message, void* UserData)
	{
		auto& Context = *static_cast<FAngelscriptEngine*>(UserData);
		FAngelscriptEngine::FDiagnostic Diagnostic;
		Diagnostic.Message = ANSI_TO_TCHAR(Message->message);
		Diagnostic.Row = Message->row;
		Diagnostic.Column = Message->col;
		Diagnostic.bIsError = Message->type == asMSGTYPE_ERROR;
		Diagnostic.bIsInfo = Message->type == asMSGTYPE_INFORMATION;
		Context.ScriptCompileError(ANSI_TO_TCHAR(Message->section), Diagnostic);
	}
}

bool FAngelscriptEngine::InitializeRuntimeSubsystems(FString& OutDiagnostic)
{
	check(bRuntimeContext && Engine != nullptr);
	Engine->SetUserData(this, GetAngelscriptRuntimeEngineOwnerUserDataType());
	ConfigSettings = GetMutableDefault<UAngelscriptSettings>();
	RuntimeConfig.bUseCanonicalStagedCompiler = true;
	RuntimeConfig.bIsEditor = GIsEditor;
	RuntimeConfig.bRunningCommandlet = IsRunningCommandlet();
	bForcePreprocessEditorCode = RuntimeConfig.bForcePreprocessEditorCode;
	bUseEditorScripts = WITH_EDITOR && ((GIsEditor && !IsRunningCommandlet()) || RuntimeConfig.bForcePreprocessEditorCode);
	TypeDatabase = MakeUnique<FAngelscriptTypeDatabase>();
	BindState = MakeUnique<FAngelscriptBindState>();
	ToStringList = MakeUnique<TArray<FToStringType>>();
	BindDatabase = MakeUnique<FAngelscriptBindDatabase>();
	BlueprintEventSignatureRegistry = MakeUnique<FBlueprintEventSignatureRegistry>();
	DocumentationState = MakeUnique<FAngelscriptDocumentationState>();
	if (!Engine->SetCompilerPipeline(asCOMPILER_PIPELINE_CANONICAL))
	{
		OutDiagnostic = TEXT("Runtime requires the canonical compiler pipeline.");
		Engine->SetUserData(nullptr, GetAngelscriptRuntimeEngineOwnerUserDataType());
		return false;
	}
	struct FProperty { asEEngineProp Name; asPWORD Value; } Properties[] = {
		{asEP_ALLOW_UNSAFE_REFERENCES, 1}, {asEP_USE_CHARACTER_LITERALS, 1},
		{asEP_ALLOW_MULTILINE_STRINGS, 1}, {asEP_SCRIPT_SCANNER, 1},
		{asEP_OPTIMIZE_BYTECODE, 1}, {asEP_AUTO_GARBAGE_COLLECT, 0},
		{asEP_ALTER_SYNTAX_NAMED_ARGS, 1}, {asEP_DISALLOW_VALUE_ASSIGN_FOR_REF_TYPE, 1},
		{asEP_ALLOW_IMPLICIT_HANDLE_TYPES, 1}, {asEP_REQUIRE_ENUM_SCOPE, 1},
		{asEP_ALWAYS_IMPL_DEFAULT_CONSTRUCT, 1}, {asEP_ALWAYS_IMPL_DEFAULT_COPY, 1},
		{asEP_ALWAYS_IMPL_DEFAULT_COPY_CONSTRUCT, 1}, {asEP_MEMBER_INIT_MODE, 0},
		{asEP_TYPECHECK_SWITCH_ENUMS, 1},
		{asEP_FLOAT_IS_FLOAT64, ConfigSettings->bScriptFloatIsFloat64 ? 1u : 0u},
#if AS_CAN_GENERATE_JIT
		{asEP_INCLUDE_JIT_INSTRUCTIONS, 1},
#endif
	};
	for (const FProperty& Property : Properties)
	{
		Engine->SetEngineProperty(Property.Name, Property.Value);
	}
	InstallJITCoordinator();
	Engine->SetMessageCallback(asFUNCTION(AngelscriptEngineRuntimeHelpers_Private::CaptureRuntimeCompilerMessage), this, asCALL_CDECL);
	Engine->SetContextCallbacks(&AngelscriptRequestContext, &AngelscriptReturnContext, nullptr);
	// These are the shared UObject allocation hooks, not a legacy startup service.
	asSetAllocScriptObjectFunction(&UASClass::AllocScriptObject, &UASClass::FinishConstructObject);
	asSetAbortConstructObjectFunction(&UASClass::AbortConstructObject);
	GameThreadTLD = asCThreadManager::GetLocalData();
	{
		FAngelscriptEngineScope Scope(*this);
		if (!BindScriptTypes())
		{
			OutDiagnostic = TEXT("Runtime host type adapter preparation failed.");
			Engine->ClearMessageCallback();
			Engine->SetUserData(nullptr, GetAngelscriptRuntimeEngineOwnerUserDataType());
			return false;
		}
	}
	Engine->SetNativeReferenceCastCallback(&AngelscriptEngineBuilderJoin_Private::CastNativeUObjectReference);
	return true;
}


bool FAngelscriptEngine::PrepareRuntimeGlobalReferences(FString& OutDiagnostic)
{
	if (!bRuntimeContext) return true;
	RuntimeGlobalReferences = MakeUnique<FAngelscriptGlobalReferences>();
	return RuntimeGlobalReferences->Prepare(*static_cast<asCScriptEngine*>(Engine), OutDiagnostic);
}

void FAngelscriptEngine::CollectRuntimeGlobalReferences(FReferenceCollector& Collector) const
{
	if (RuntimeGlobalReferences && Engine && TypeDatabase)
		RuntimeGlobalReferences->Collect(*static_cast<asCScriptEngine*>(Engine), *TypeDatabase, Collector);
}

void FAngelscriptEngine::RetireRuntimeContext()
{
	if (!Engine) return;
	// Native collections can outlive this SDK. Deinitialize their owned script
	// instances while callbacks still have valid functions and type storage.
	TArray<UClass*> OwnedSubsystemClasses;
	for (UClass* ClassObject : TObjectRange<UClass>())
	{
		const UASClass* ScriptClass = UASClass::GetFirstASClass(ClassObject);
		if (ScriptClass && ScriptClass->OwnerScriptEngine == Engine
			&& ClassObject->IsChildOf(USubsystem::StaticClass()))
			OwnedSubsystemClasses.Add(ClassObject);
	}
	for (UClass* Class : OwnedSubsystemClasses)
		FSubsystemCollectionBase::DeactivateExternalSubsystem(Class);
	Engine->SetNativeReferenceCastCallback(nullptr);
	UninstallJITCoordinator();
	bReadyForPublication = false;
	FunctionRouteState.Reset();
	ReleaseContextsForScriptEngine(GAngelscriptContextPool.FreeContexts, Engine);
	ReleaseContextsForScriptEngine(GlobalContextPool, Engine);
	InterfaceMethodSignatures.Reset();
	// A surviving UE instance must lose every route into SDK-owned memory first.
	for (UClass* ClassObject : TObjectRange<UClass>())
	{
		auto* Class = Cast<UASClass>(ClassObject);
		if (!Class || Class->OwnerScriptEngine != Engine) continue;
		Class->ScriptTypePtr = nullptr;
		Class->OwnerScriptEngine = nullptr;
		Class->ConstructFunction = nullptr;
		for (TFieldIterator<UFunction> It(Class, EFieldIteratorFlags::ExcludeSuper); It; ++It)
		{
			if (auto* Function = Cast<UASFunction>(*It))
			{
				Function->ScriptFunction = nullptr;
				Function->ValidateFunction = nullptr;
			}
		}
		if (Class->IsRooted()) Class->RemoveFromRoot();
		Class->ClearFlags(RF_Standalone);
	}
	auto RetirePackage = [&](UPackage* Package, bool bPublished, bool bRooted)
	{
		if (!Package) return;
		ForEachObjectWithPackage(Package, [](UObject* Object)
		{
			if (auto* Struct = Cast<UASStruct>(Object))
			{
				Struct->ScriptType = nullptr;
				Struct->UpdateScriptType();
			}
			if (Object->IsRooted()) Object->RemoveFromRoot();
			Object->ClearFlags(RF_Standalone);
			return true;
		}, false);
		if (bPublished)
		{
			// Reflection objects may outlive their SDK. Retire this owner's public
			// name without collecting or replacing objects still held by UE.
			const FString RetiredName = Package->GetName() + TEXT("_Retired_")
				+ FGuid::NewGuid().ToString(EGuidFormats::Digits);
			const ERenameFlags RenameFlags = REN_DontCreateRedirectors | REN_NonTransactional;
			if (Package->Rename(*RetiredName, nullptr, RenameFlags | REN_Test)
				&& Package->Rename(*RetiredName, nullptr, RenameFlags))
			{
#if WITH_METADATA
				AngelscriptEngineRuntimeHelpers_Private::RehashRuntimePackageMetadata(*Package);
#endif
				Package->ClearPackageFlags(PKG_CompiledIn);
				Package->SetFlags(RF_Transient);
			}
			else
			{
				UE_LOG(Angelscript, Error, TEXT("Could not retire the stopped Runtime package: %s"), *Package->GetName());
			}
		}
		if (bRooted) Package->RemoveFromRoot();
	};
	RetirePackage(AngelscriptPackage, bRuntimePackagePublished, bRuntimePackageRooted);
	bRuntimePackagePublished = false;
	bRuntimePackageRooted = false;
	FAngelscriptStaticTypeInfoRegistry::ClearForEngine(Engine);
	AngelscriptEngineBuilderJoin_Private::ClearEngineTypeContext(Engine);
	ActiveClassesByName.Reset();
	ActiveEnumsByName.Reset();
	ActiveDelegatesByName.Reset();
	ActiveModules.Reset();
	ModulesByScriptModule.Reset();
	TransientCodeModeModules.Reset();
	RuntimeGlobalReferences.Reset();
	AngelscriptPackage = nullptr;
	Engine->SetUserData(nullptr, GetAngelscriptRuntimeEngineOwnerUserDataType());
}


void FAngelscriptEngine::AcquireProcessPackages()
{
	check(IsInGameThread());

	if (bHoldsProcessPackageReference)
	{
		return;
	}

	using namespace AngelscriptEnginePackages_Private;

	AngelscriptPackage = CreatePackage(ScriptPackageName);
	check(AngelscriptPackage != nullptr);
	AngelscriptPackage->SetFlags(RF_Public | RF_Standalone);
	AngelscriptPackage->SetPackageFlags(PKG_CompiledIn);
	if (GAngelscriptPackageRefCount++ == 0 && !AngelscriptPackage->IsRooted())
	{
		AngelscriptPackage->AddToRoot();
	}

	bHoldsProcessPackageReference = true;
}

void FAngelscriptEngine::ReleaseProcessPackages()
{
	if (!bHoldsProcessPackageReference)
	{
		AngelscriptPackage = nullptr;
		return;
	}

	if (AngelscriptPackage != nullptr && GAngelscriptPackageRefCount > 0 && --GAngelscriptPackageRefCount == 0)
	{
		if (AngelscriptPackage->IsValidLowLevelFast() && AngelscriptPackage->IsRooted())
		{
			AngelscriptPackage->RemoveFromRoot();
		}
		if (AngelscriptPackage->IsValidLowLevelFast())
		{
			AngelscriptPackage->ClearFlags(RF_Standalone);
		}
	}

	bHoldsProcessPackageReference = false;
	AngelscriptPackage = nullptr;
}


asIScriptContext* AngelscriptRequestContext(asIScriptEngine* Engine, void* Data)
{
	// Take a context from the thread-local pool if we have one
	auto& LocalPool = GAngelscriptContextPool;
	if (asCContext* Context = TryTakeContextFromPool(LocalPool.FreeContexts, Engine))
	{
		check(Context->GetState() != asEXECUTION_ACTIVE);
		check(Context->GetState() != asEXECUTION_SUSPENDED);
		return Context;
	}

	return CreateConfiguredContext(Engine);
}

void AngelscriptReturnContext(asIScriptEngine* Engine, asIScriptContext* Context, void* Data)
{
	asCContext* ConcreteContext = static_cast<asCContext*>(Context);
	ResetContextForPooling(ConcreteContext);

	// Return context to the thread local context poos
	auto& LocalPool = GAngelscriptContextPool;
	if (LocalPool.FreeContexts.Num() < AS_MAX_POOLED_CONTEXTS)
	{
		LocalPool.FreeContexts.Push(ConcreteContext);
		return;
	}

	// Can't add to global pool, just deallocate
	Context->Release();
}

FAngelscriptPooledContextBase::FAngelscriptPooledContextBase()
{
	Init(asCThreadManager::GetLocalData(), nullptr);
}

FAngelscriptPooledContextBase::FAngelscriptPooledContextBase(asIScriptEngine* DesiredScriptEngine)
{
	Init(asCThreadManager::GetLocalData(), DesiredScriptEngine);
}

FAngelscriptGameThreadScopeWorldContext::FAngelscriptGameThreadScopeWorldContext(
	UObject* WorldContext, asIScriptEngine* DesiredScriptEngine)
	: OwnerEngine(DesiredScriptEngine
		? FAngelscriptEngine::TryGetByScriptEngine(DesiredScriptEngine)
		: FAngelscriptEngine::TryGetCurrentEngine())
	, PreviousWorldContext(FAngelscriptEngine::GetAmbientWorldContext())
	, PreviousOwnerWorldContext(OwnerEngine ? OwnerEngine->GetCurrentWorldContextObject() : nullptr)
{
	if (OwnerEngine) OwnerEngine->WorldContextObject = WorldContext;
	SetAmbientWorldContext(WorldContext);
}

FAngelscriptGameThreadScopeWorldContext::~FAngelscriptGameThreadScopeWorldContext()
{
	if (OwnerEngine) OwnerEngine->WorldContextObject = PreviousOwnerWorldContext;
	SetAmbientWorldContext(PreviousWorldContext);
}

FAngelscriptContext::FAngelscriptContext(UObject* WorldContext, asIScriptEngine* DesiredScriptEngine)
	: FAngelscriptPooledContextBase(asCThreadManager::GetLocalData(), DesiredScriptEngine)
{
	if (FAngelscriptEngine::CanUseGameThreadData())
		WorldContextScope.Emplace(WorldContext, (*this)->GetEngine());
}

FAngelscriptGameThreadContext::FAngelscriptGameThreadContext(UObject* WorldContext, asIScriptEngine* DesiredScriptEngine)
	: FAngelscriptPooledContextBase(FAngelscriptEngine::GameThreadTLD, DesiredScriptEngine)
	, WorldContextScope(WorldContext, (*this)->GetEngine())
{
}

void FAngelscriptPooledContextBase::PrepareExternal(asIScriptFunction* Function)
{
	(*this)->Prepare(Function);
}

void FAngelscriptPooledContextBase::ExecuteExternal()
{
	(*this)->Execute();
}

void FAngelscriptPooledContextBase::Init(asCThreadLocalData* tld, asIScriptEngine* DesiredScriptEngine)
{
	asCContext* ActiveContext = tld->activeContext;
	if (ActiveContext != nullptr)
	{
		auto State = ActiveContext->m_status;
		if (State == asEXECUTION_ACTIVE
			&& (DesiredScriptEngine == nullptr || ActiveContext->GetEngine() == DesiredScriptEngine))
		{
			Context = ActiveContext;
			Context->PushState();
			bWasNested = true;
			return;
		}
	}

	// Take a context from the thread-local pool if we have one
	auto& LocalPool = GAngelscriptContextPool;
	if (DesiredScriptEngine == nullptr)
	{
		if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
		{
			DesiredScriptEngine = CurrentEngine->GetScriptEngine();
		}
	}

	if (asCContext* MatchingContext = TryTakeContextFromPool(LocalPool.FreeContexts, DesiredScriptEngine))
	{
		Context = MatchingContext;
		check(Context->GetState() != asEXECUTION_ACTIVE);
		check(Context->GetState() != asEXECUTION_SUSPENDED);
		bWasNested = false;
		return;
	}

	// Take a context from the global pool if we have one
	if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
	{
		if (DesiredScriptEngine == nullptr || CurrentEngine->GetScriptEngine() == DesiredScriptEngine)
		{
			FScopeLock Lock(&CurrentEngine->GlobalContextPoolLock);
			if (asCContext* MatchingContext = TryTakeContextFromPool(CurrentEngine->GlobalContextPool, DesiredScriptEngine))
			{
				Context = MatchingContext;
				Context->MovedToNewThread();
				check(Context->GetState() != asEXECUTION_ACTIVE);
				check(Context->GetState() != asEXECUTION_SUSPENDED);
				bWasNested = false;
				return;
			}
		}
	}

	// Create a new context if none was found
	if (DesiredScriptEngine != nullptr)
	{
		Context = CreateConfiguredContext(DesiredScriptEngine);
	}
	else
	{
		auto& Manager = FAngelscriptEngine::Get();
		Context = Manager.CreateContext();
	}
	bWasNested = false;
}

FAngelscriptPooledContextBase::FAngelscriptPooledContextBase(FAngelscriptPooledContextBase&& Other)
{
	Context = Other.Context;
	bWasNested = Other.bWasNested;
	Other.Context = nullptr;
}

FAngelscriptPooledContextBase::~FAngelscriptPooledContextBase()
{
	if (Context == nullptr)
		return;

	if (bWasNested)
	{
		Context->PopState();
		return;
	}

	ResetContextForPooling(Context);

	// Return context to the thread local context poos
	auto& LocalPool = GAngelscriptContextPool;
	if (LocalPool.FreeContexts.Num() < AS_MAX_POOLED_CONTEXTS)
	{
		LocalPool.FreeContexts.Push(Context);
		return;
	}

	// Local context pool is full, return it to the global one
	FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine();
	if (CurrentEngine != nullptr && CurrentEngine->GetScriptEngine() == Context->GetEngine())
	{
		FScopeLock Lock(&CurrentEngine->GlobalContextPoolLock);
		if (CurrentEngine->GlobalContextPool.Num() < AS_MAX_POOLED_CONTEXTS)
		{
			CurrentEngine->GlobalContextPool.Push(Context);
			return;
		}
	}

	// Global context pool is also full, just deallocate the context
	Context->Release();
}

FAngelscriptContextPool::~FAngelscriptContextPool()
{
	// NOTE: Don't access FAngelscriptEngine here since this destructor is being called at the destruction of every thread (it's a thread_local)
	// and there's no guarantee AngelscriptManager is still around (e.g. if another global static destroys a thread in the destructor).
	if (IsEngineExitRequested())
		return;
	for (auto* Context : FreeContexts)
		Context->Release();
}


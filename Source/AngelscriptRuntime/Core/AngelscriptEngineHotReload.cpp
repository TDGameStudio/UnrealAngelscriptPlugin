#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptEngineInternal.h"

#include "AngelscriptPerformanceStats.h"
#include "AngelscriptSourceProvider.h"
#include "Debugging/AngelscriptDebugServer.h"
#include "Engine/Engine.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Misc/ScopedSlowTask.h"
#include "Runtime/AngelscriptRuntimeReloadService.h"
#include "RuntimeJIT/AngelscriptJITCoordinator.h"
#include "StaticJIT/AngelscriptJITLibraryRouter.h"
#include "Testing/AngelscriptScriptTestHotReloadRunner.h"
#include "Testing/AngelscriptScriptTestRegistry.h"
#include "Testing/AngelscriptScriptTestRunner.h"
#include "Testing/AngelscriptTestSettings.h"

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
#include "Testing/AngelscriptScriptTestAutomation.h"
#endif

#include "StartAngelscriptHeaders.h"
#include "as_module.h"
#include "as_scriptengine.h"
#include "EndAngelscriptHeaders.h"

void FAngelscriptEngine::StartHotReloadThread()
{
	if (!bUseHotReloadCheckerThread)
		return;
	if (bHotReloadThreadStarted)
		return;
	bHotReloadThreadStarted = true;

	// Do a check to start with before starting the thread,
	// this will pre-fill all the timestamps. Discard the actual file change events.
	CheckForFileChanges();
	FileChangesDetectedForReload.Empty();

#if AS_CAN_HOTRELOAD
	struct FAngelscriptHotReloadThread : public FRunnable
	{
		bool bRunning = true;

		uint32 Run() override
		{
			auto& Manager = FAngelscriptEngine::Get();
			while(bRunning)
			{
				if (!Manager.bUseHotReloadCheckerThread)
					break;

				if (Manager.bWaitingForHotReloadResults)
				{
					Manager.CheckForFileChanges();
					Manager.bWaitingForHotReloadResults = false;
				}
				FPlatformProcess::Sleep(0.001f);
			}
			return 0;
		}

		void Stop() override { bRunning = false; }
		void Exit() override { bRunning = false; }
	};

	FRunnableThread::Create(new FAngelscriptHotReloadThread(), TEXT("AngelscriptHotReload"), 0, EThreadPriority::TPri_Lowest);
#endif
}


void FAngelscriptEngine::ReplaceScriptAssetContent(FString AssetName, TArray<FString> AssetContent)
{
#if WITH_AS_DEBUGSERVER
	FAngelscriptReplaceAssetDefinition Message;
	Message.AssetName = AssetName;
	Message.Lines = AssetContent;
	DebugServer->SendMessageToAll(EDebugMessageType::ReplaceAssetDefinition, Message);
#endif
}


void FAngelscriptEngine::DiscoverTests()
{
	const UAngelscriptTestSettings* TestSettings = GetDefault<UAngelscriptTestSettings>();
	const bool bDiscoveryEnabled =
		TestSettings->bEnableTestDiscovery
		&& !bSimulateCooked
#if WITH_EDITOR
		&& !IsRunningCookCommandlet();
#else
		;
#endif
	if (bDiscoveryEnabled && TestSettings->bRegisterWithUnrealAutomation)
	{
		FAngelscriptScriptTestAutomation::Get().Startup();
	}
	const TArray<TSharedRef<FAngelscriptModuleDesc>> ActiveModuleList =
		GetActiveModules();
	const FAngelscriptScriptTestRegistryBuildResult ScriptSuiteResult =
		FAngelscriptScriptTestRegistry::Get().Rebuild(
			ActiveModuleList,
			bDiscoveryEnabled);
	for (const FAngelscriptScriptTestDiagnostic& Diagnostic :
		ScriptSuiteResult.Diagnostics)
	{
		FAngelscriptEngine::FDiagnostic EngineDiagnostic;
		EngineDiagnostic.Row = Diagnostic.SourceLine;
		EngineDiagnostic.Column = 1;
		EngineDiagnostic.bIsError = true;
		EngineDiagnostic.bIsInfo = false;
		EngineDiagnostic.Message = Diagnostic.Message;
		ScriptCompileError(Diagnostic.SourceFile, EngineDiagnostic);
	}

	if (!bDiscoveryEnabled)
	{
		return;
	}
}

bool FAngelscriptEngine::PerformHotReload(
	ECompileType CompileType,
	const TArray<FFilenamePair>& InReloadFiles,
	ECompileResult* OutCompileResult,
	const bool bRejectStructuralChanges)
{
	AS_PERF_SCOPE_RELOAD_HOT_RELOAD();
	if (OutCompileResult != nullptr)
	{
		*OutCompileResult = ECompileResult::Error;
	}

	TGuardValue<bool> ScopeHotReloading(bIsHotReloading, true);
	FAngelscriptScopeTimer Timer(TEXT("==script reload total =="));

	// Create progress indicator
	FScopedSlowTask SlowTask(3.f, FText::FromString(TEXT("Angelscript Hot Reload")));
	if (CompileType == ECompileType::FullReload && bIsInitialCompileFinished)
		SlowTask.MakeDialogDelayed(0.5f);
	SlowTask.EnterProgressFrame(0.5f);

	const FAngelscriptPreprocessorContext PreprocessorContext =
		FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();

	TSet<FFilenamePair> AlreadyDeletedFiles;
	TArray<FFilenamePair> FileList;
	FileList.Append(InReloadFiles);

	// Any files we tried to reload before but failed to should also be reload now.
	auto& FileManager = IFileManager::Get();
	for (auto& FailedFile : PreviouslyFailedReloadFiles)
	{
		// If it was already deleted before, remember that
		if (!FileManager.FileExists(*FailedFile.AbsolutePath))
			AlreadyDeletedFiles.Add(FailedFile);

		FileList.AddUnique(FailedFile);
	}
	PreviouslyFailedReloadFiles.Empty();

	// Start with only directly changed/deleted files; CompileModules uses
	// FAngelscriptModuleDependencyIndex + symbol-level early cutoff to pull in
	// only genuinely affected consumer modules.
	TSet<FFilenamePair> FilesToHotReload;
	if (FileList.Num() > 0)
	{
		FilesToHotReload.Append(FileList);
	}

	// Build raw module shells for all directly changed/deleted files
	TSet<FString> DeletedModuleNames;
	TArray<FAngelscriptSource> ReloadSources;
	TArray<bool> ReloadDeletedFlags;
	ReloadSources.Reserve(FilesToHotReload.Num());
	ReloadDeletedFlags.Reserve(FilesToHotReload.Num());
	for (const auto& PathPair : FilesToHotReload)
	{
		const bool bTreatAsDeleted = AlreadyDeletedFiles.Num() != 0 && AlreadyDeletedFiles.Contains(PathPair);
		if (bTreatAsDeleted)
		{
			for (const TPair<FName, TSharedRef<FAngelscriptModuleDesc>>& ActivePair : ActiveModules)
			{
				for (const FAngelscriptModuleDesc::FCodeSection& Section : ActivePair.Value->Code)
				{
					if ((!PathPair.AbsolutePath.IsEmpty() && Section.AbsoluteFilename == PathPair.AbsolutePath)
						|| (!PathPair.RelativePath.IsEmpty() && Section.RelativeFilename == PathPair.RelativePath))
					{
						DeletedModuleNames.Add(ActivePair.Value->ModuleName);
						break;
					}
				}
			}
		}
		ReloadSources.Add(AngelscriptEngineSourceProvider_Private::MakeSourceFromFilenamePair(PathPair));
		ReloadDeletedFlags.Add(bTreatAsDeleted);
	}

	TArray<FAngelscriptRawModuleBuildInput> ReloadInputs;
	ReloadInputs.Reserve(ReloadSources.Num());
	for (int32 Index = 0; Index < ReloadSources.Num(); ++Index)
	{
		ReloadInputs.Add(FAngelscriptRawModuleBuildInput{ &ReloadSources[Index], ReloadDeletedFlags[Index] });
	}

	TArray<TSharedRef<FAngelscriptModuleDesc>> ModulesToCompile;
	FString ReloadShellError;
	if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
		ReloadInputs,
		Dependencies.SourceProvider.Get(),
		ModulesToCompile,
		ReloadShellError,
		&PreprocessorContext))
	{
		UE_LOG(Angelscript, Error, TEXT("Hot reload failed loading sources (%s). Keeping all old angelscript code."), *ReloadShellError);
		PreviouslyFailedReloadFiles.Append(FileList);
		EmitDiagnostics();
		return false;
	}

	// Notify for progress after source loading
	SlowTask.EnterProgressFrame(2.5f);

	// Retire any leaf that still owns objects from a module which
	// is about to be replaced. This deliberately happens before class
	// generation swaps the module so AfterEach/teardown callbacks still
	// execute against the generation that created the leaf.
	TSet<FString> ReloadedModuleNames;
	ReloadedModuleNames.Reserve(ModulesToCompile.Num());
	for (const TSharedRef<FAngelscriptModuleDesc>& Module : ModulesToCompile)
	{
		ReloadedModuleNames.Add(Module->ModuleName);
	}
	if (!ReloadedModuleNames.IsEmpty())
	{
		FAngelscriptScriptTestRunner::CancelModules(
			ReloadedModuleNames,
			TEXT("the owning AngelScript module is being hot reloaded"));
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
		FAngelscriptScriptTestAutomation::Get().
			CancelModulesBeforeReload(ReloadedModuleNames);
#endif
		if (ScriptTestHotReloadRunner != nullptr)
		{
			ScriptTestHotReloadRunner->CancelModulesBeforeReload(
				ReloadedModuleNames);
		}
	}

	TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
	FAngelscriptCompileOptions CompileOptions;
	CompileOptions.CachePolicy =
		EAngelscriptCompileCachePolicy::ForceClean;
	CompileOptions.bRejectStructuralChanges = bRejectStructuralChanges;
	CompileOptions.RemovedModuleNames = MoveTemp(DeletedModuleNames);
	CompileOptions.ExpandDependentModules =
		[this, PreprocessorContext](
			const TSet<FString>& ModuleNames,
			TArray<TSharedRef<FAngelscriptModuleDesc>>& OutModules) -> bool
		{
			if (!ModuleNames.IsEmpty())
			{
				FAngelscriptScriptTestRunner::CancelModules(
					ModuleNames,
					TEXT("the owning AngelScript module is being hot reloaded"));
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
				FAngelscriptScriptTestAutomation::Get().CancelModulesBeforeReload(ModuleNames);
#endif
				if (ScriptTestHotReloadRunner != nullptr)
				{
					ScriptTestHotReloadRunner->CancelModulesBeforeReload(ModuleNames);
				}
			}
			TArray<FAngelscriptSource> DepSources;
			for (const FString& ModName : ModuleNames)
			{
				if (const TSharedRef<FAngelscriptModuleDesc>* Existing = ActiveModules.Find(MakeModuleName(ModName)))
				{
					for (const FAngelscriptModuleDesc::FCodeSection& Section : (*Existing)->Code)
					{
						DepSources.Add(AngelscriptEngineSourceProvider_Private::MakeSourceFromFilenamePair(
							FFilenamePair{ Section.AbsoluteFilename, Section.RelativeFilename, Section.VirtualPath }));
					}
				}
			}
			TArray<FAngelscriptRawModuleBuildInput> DepInputs;
			DepInputs.Reserve(DepSources.Num());
			for (const FAngelscriptSource& DepSource : DepSources)
			{
				DepInputs.Add(FAngelscriptRawModuleBuildInput{ &DepSource, false });
			}
			FString DepShellError;
			return FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
				DepInputs,
				Dependencies.SourceProvider.Get(),
				OutModules,
				DepShellError,
				&PreprocessorContext);
		};
	ECompileResult Result =
		CompileModules(
			CompileType,
			ModulesToCompile,
			CompiledModules,
			CompileOptions);
	if (OutCompileResult != nullptr)
	{
		*OutCompileResult = Result;
	}
	if (Result == ECompileResult::ErrorNeedFullReload)
	{
		return false;
	}
	else if (Result == ECompileResult::Error)
	{
		return false;
	}

	// CompileModules has now returned, so the Cache V2 compile mutation guard is
	// released and the accepted module swap/current-function snapshot is the
	// authoritative Engine state. Re-match copied Provider catalogs here before
	// post-compile consumers observe the hot-reload result. A failed compile
	// returns above and therefore cannot replace the last-good bindings.
	const FAngelscriptJITLibraryRouteRefreshResult StaticJITRouting =
		FAngelscriptJITLibraryRouter::Refresh(*this);
	if (!StaticJITRouting.IsApplied())
	{
		UE_LOG(Angelscript, Warning, TEXT("%s"), *StaticJITRouting.Detail);
	}
	else if (StaticJITRouting.PublishedNativeCount > 0)
	{
		UE_LOG(Angelscript, Display, TEXT("%s"), *StaticJITRouting.Detail);
	}
	else
	{
		UE_LOG(Angelscript, Verbose, TEXT("%s"), *StaticJITRouting.Detail);
	}

	// In the scenario where the initial compile fails and the user presses "Try Again" GEngine is nullptr.
	// Since the unit tests assumes an existing GEngine we need to skip the unit testing in that case.
	// Asset Manager initial scan should be completed also to queue tests for executing after hot reload finishes.
	if(Result == ECompileResult::FullyHandled || Result == ECompileResult::PartiallyHandled)
	{
		FAngelscriptPostCompileClassCollection& PostCompileDelegate = GetPostCompileClassCollection();
			if (PostCompileDelegate.IsBound())
				PostCompileDelegate.Broadcast(CompiledModules);

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
		if (bIsInitialCompileFinished && bCompletedAssetScan)
		{
			// Publish exactly once at the successful hot-reload transaction
			// boundary. Failed preprocess/compile paths retain the previous
			// immutable registry generation.
			DiscoverTests();
			if (GIsEditor
				&& GEngine != nullptr
				&& ScriptTestHotReloadRunner != nullptr
				&& ScriptTestHotReloadRunner->
					ShouldRunTestsOnHotReload())
			{
				ScriptTestHotReloadRunner->PrepareTests(
					CompiledModules);
			}
		}
#endif
	}

#if WITH_AS_DEBUGSERVER
	// Make sure all our breakpoints are applied to modules that might be newly compiled now
	if (DebugServer != nullptr)
		DebugServer->ReapplyBreakpoints();
#endif

	return true;
}


void FAngelscriptEngine::CheckForHotReload(ECompileType CompileType)
{
	ProcessQueuedHotReload(CompileType, nullptr, nullptr);
}

void FAngelscriptEngine::PushHotReloadApplicationFreeze()
{
	++HotReloadApplicationFreezeCount;
}

void FAngelscriptEngine::PopHotReloadApplicationFreeze()
{
	if (HotReloadApplicationFreezeCount > 0)
	{
		--HotReloadApplicationFreezeCount;
	}
}

bool FAngelscriptEngine::IsHotReloadApplicationFrozen() const
{
	return HotReloadApplicationFreezeCount > 0;
}

bool FAngelscriptEngine::TryProcessQueuedHotReload()
{
	return ProcessQueuedHotReload(
		ECompileType::SoftReloadOnly,
		nullptr,
		nullptr);
}

bool FAngelscriptEngine::ProcessQueuedHotReload(
	ECompileType CompileType,
	ECompileResult* OutCompileResult,
	TArray<FFilenamePair>* OutConsumedFiles,
	const bool bRejectStructuralChanges)
{
	if (IsHotReloadApplicationFrozen())
	{
		return false;
	}

	// A test callback can itself modify a script file (for example through a
	// helper command). Never consume the queued changes while script code is
	// still on the stack; the next engine tick will process the same queue.
	if (FAngelscriptScriptTestRunner::IsExecutingScriptCallback())
		return false;

	if (bUseHotReloadCheckerThread)
	{
		// Still waiting for hot reload results to come back,
		// so don't do anything for now.
		if (bWaitingForHotReloadResults)
			return false;
	}

	// Check if anything is queued for hot reload
	TArray<FFilenamePair> FileList;

	FileList.Append(FileChangesDetectedForReload);
	FileChangesDetectedForReload.Empty();

	// If any files were deleted, this should also cause a hotreload
	// We delay hotreloads from deletions slightly so if this was a rename instead of a delete we will see the new file right away
	if (FileList.Num() != 0 || FPlatformTime::Seconds() - LastFileChangeDetectedTime > 0.2)
	{
		for (const auto& DeletedFile : FileDeletionsDetectedForReload)
			FileList.AddUnique(DeletedFile);
		FileDeletionsDetectedForReload.Empty();
	}

	if (CompileType != ECompileType::SoftReloadOnly)
	{
		for (const auto& QueuedFile : QueuedFullReloadFiles)
			FileList.AddUnique(QueuedFile);
		QueuedFullReloadFiles.Empty();
	}

	if (FileList.Num() != 0)
	{
		UE_LOG(Angelscript, Log, TEXT("Primary engine consuming %d queued script file change(s) for hot reload."), FileList.Num());

		if (OutConsumedFiles != nullptr)
		{
			*OutConsumedFiles = FileList;
		}

		// The background scanner or explicit packaged request gave us work;
		// compilation and activation still happen on this game-thread safe point.
		PerformHotReload(
			CompileType,
			FileList,
			OutCompileResult,
			bRejectStructuralChanges);
		if (bUseHotReloadCheckerThread)
		{
			bWaitingForHotReloadResults = true;
		}
		return true;
	}

	if (OutConsumedFiles != nullptr)
	{
		OutConsumedFiles->Reset();
	}
	if (bUseHotReloadCheckerThread)
	{
		bWaitingForHotReloadResults = true;
	}
	return false;
}

EAngelscriptRuntimeReloadRequestStatus
FAngelscriptEngine::RequestPackagedRuntimeReload()
{
#if !AS_CAN_HOTRELOAD
	return EAngelscriptRuntimeReloadRequestStatus::Disabled;
#else
	if (RuntimeConfig.bIsEditor
		|| PackagedRuntimeReloadMode ==
			EAngelscriptPackagedRuntimeReloadMode::Disabled)
	{
		return EAngelscriptRuntimeReloadRequestStatus::Disabled;
	}

	if (Engine == nullptr)
	{
		return EAngelscriptRuntimeReloadRequestStatus::ShuttingDown;
	}

	if (bPackagedRuntimeReloadQueued
		|| bIsHotReloading
		|| CompletedPackagedRuntimeReloadResult.IsSet())
	{
		return EAngelscriptRuntimeReloadRequestStatus::Busy;
	}

	bPackagedRuntimeReloadQueued = true;
	return EAngelscriptRuntimeReloadRequestStatus::Queued;
#endif
}

bool FAngelscriptEngine::ConsumePackagedRuntimeReloadResult(
	FAngelscriptRuntimeReloadResult& OutResult)
{
	if (!CompletedPackagedRuntimeReloadResult.IsSet())
	{
		return false;
	}

	OutResult = MoveTemp(CompletedPackagedRuntimeReloadResult.GetValue());
	CompletedPackagedRuntimeReloadResult.Reset();
	return true;
}

void FAngelscriptEngine::PrimePackagedRuntimeReloadState()
{
#if AS_CAN_HOTRELOAD
	if (RuntimeConfig.bIsEditor
		|| PackagedRuntimeReloadMode ==
			EAngelscriptPackagedRuntimeReloadMode::Disabled
		|| bPackagedRuntimeReloadPrimed)
	{
		return;
	}

	// The first content scan establishes the baseline and must never present
	// every startup source as a post-startup edit.
	CheckForFileChanges();
	FileChangesDetectedForReload.Reset();
	FileDeletionsDetectedForReload.Reset();
	bPackagedRuntimeReloadPrimed = true;
	NextPackagedRuntimeReloadScan =
		FPlatformTime::Seconds() + PackagedRuntimeReloadScanIntervalSeconds;
#endif
}

void FAngelscriptEngine::CollectChangedModuleNames(
	const TArray<FFilenamePair>& Files,
	TArray<FString>& OutModuleNames) const
{
	OutModuleNames.Reset();
	for (const FFilenamePair& File : Files)
	{
		bool bMatchedActiveModule = false;
		for (const TPair<FString, TSharedRef<FAngelscriptModuleDesc>>& Pair :
			ActiveModules)
		{
			for (const auto& Section : Pair.Value->Code)
			{
				if (Section.RelativeFilename == File.RelativePath
					|| Section.AbsoluteFilename == File.AbsolutePath)
				{
					OutModuleNames.AddUnique(Pair.Value->ModuleName);
					bMatchedActiveModule = true;
					break;
				}
			}
		}

		// New files have no active descriptor yet. Their established module
		// convention is the relative filename without the .as suffix.
		if (!bMatchedActiveModule)
		{
			OutModuleNames.AddUnique(
				FPaths::GetBaseFilename(File.RelativePath));
		}
	}
	OutModuleNames.Sort();
}

void FAngelscriptEngine::TickPackagedRuntimeReload()
{
#if AS_CAN_HOTRELOAD
	if (RuntimeConfig.bIsEditor
		|| PackagedRuntimeReloadMode ==
			EAngelscriptPackagedRuntimeReloadMode::Disabled)
	{
		return;
	}

	PrimePackagedRuntimeReloadState();
	const double CurrentTime = FPlatformTime::Seconds();
	if (PackagedRuntimeReloadMode ==
			EAngelscriptPackagedRuntimeReloadMode::Automatic
		&& !bPackagedRuntimeReloadQueued
		&& !CompletedPackagedRuntimeReloadResult.IsSet()
		&& CurrentTime >= NextPackagedRuntimeReloadScan)
	{
		bPackagedRuntimeReloadQueued = true;
	}

	if (!bPackagedRuntimeReloadQueued
		|| bIsHotReloading
		|| FAngelscriptScriptTestRunner::IsExecutingScriptCallback())
	{
		return;
	}

	bPackagedRuntimeReloadQueued = false;
	NextPackagedRuntimeReloadScan =
		CurrentTime + PackagedRuntimeReloadScanIntervalSeconds;
	CheckForFileChanges();

	ECompileResult CompileResult = ECompileResult::Error;
	TArray<FFilenamePair> ConsumedFiles;
	bool bAttempted = false;
	if (!FileDeletionsDetectedForReload.IsEmpty())
	{
		// Removing a live module is structural by definition. Packaged Runtime
		// rejects the whole observed transaction without asking the preprocessor
		// to synthesize an unload against live UObject/class state.
		ConsumedFiles = FileChangesDetectedForReload;
		for (const FFilenamePair& Deleted : FileDeletionsDetectedForReload)
		{
			ConsumedFiles.AddUnique(Deleted);
		}
		FileChangesDetectedForReload.Reset();
		FileDeletionsDetectedForReload.Reset();
		CompileResult = ECompileResult::ErrorNeedFullReload;
		bAttempted = true;
	}
	else
	{
		bAttempted = ProcessQueuedHotReload(
			ECompileType::SoftReloadOnly,
			&CompileResult,
			&ConsumedFiles,
			true);
	}

	FAngelscriptRuntimeReloadResult Result;
	CollectChangedModuleNames(ConsumedFiles, Result.ChangedModuleNames);
	Result.RecompiledModuleCount = Result.ChangedModuleNames.Num();
	Result.CacheMissCount = bAttempted
		? Result.RecompiledModuleCount
		: 0;
	if (!bAttempted)
	{
		Result.Outcome = EAngelscriptRuntimeReloadOutcome::NoChanges;
		Result.Diagnostics = TEXT("No loose AngelScript source changes were detected.");
	}
	else if (CompileResult == ECompileResult::FullyHandled
		|| CompileResult == ECompileResult::PartiallyHandled)
	{
		Result.Outcome = EAngelscriptRuntimeReloadOutcome::AppliedCodeOnly;
		Result.Diagnostics = TEXT("The code-only generation was activated at the game-thread safe point.");
	}
	else if (CompileResult == ECompileResult::ErrorNeedFullReload)
	{
		Result.Outcome = EAngelscriptRuntimeReloadOutcome::RequiresRestart;
		Result.Diagnostics = TEXT("A structural change requires restart; the last good active generation was retained.");
	}
	else
	{
		Result.Outcome = EAngelscriptRuntimeReloadOutcome::CompileFailed;
		Result.Diagnostics = TEXT("Compilation failed; the last good active generation was retained.");
	}

	UE_LOG(Angelscript, Display,
		TEXT("[RuntimeReload] Outcome=%u ChangedModules=%s ChangedKeys=%s Detail=%s"),
		static_cast<uint32>(Result.Outcome),
		*FString::Join(Result.ChangedModuleNames, TEXT(",")),
		*FString::Join(Result.ChangedModuleKeys, TEXT(",")),
		*Result.Diagnostics);
	CompletedPackagedRuntimeReloadResult.Emplace(MoveTemp(Result));
#endif
}


void FAngelscriptEngine::Tick(float DeltaTime)
{
	if (JITCoordinator != nullptr)
	{
		JITCoordinator->ProcessRuntimeSafePoint(*this);
	}
	if (bRuntimeContext)
	{
		return;
	}
	TickPackagedRuntimeReload();

#if AS_CAN_HOTRELOAD
	if (bScriptDevelopmentMode)
	{
		// In the scenario where the initial compile fails and the user press "Try Again" GEngine is nullptr.
		// Since the unit tests assumes an existing GEngine we need to skip the unit testing in that case.
		if (GEngine != nullptr
			&& ScriptTestHotReloadRunner != nullptr)
		{
			const bool bAllScriptTestsPass =
				ScriptTestHotReloadRunner->RunTests(this);
			if (!bAllScriptTestsPass)
			{
				EmitDiagnostics();
			}
		}

		// Only check for hot reloads periodically instead of every tick
		if (bUseHotReloadCheckerThread)
		{
			double CurrentTime = FPlatformTime::Seconds();
			if (NextHotReloadCheck > CurrentTime && !bWaitingForHotReloadResults)
				return;
			NextHotReloadCheck = CurrentTime + 0.1;
		}

		// If we're in PIE or cooked, only soft reloads are allowed,
		// otherwise we can do a full reload and reinstantiate all
		// editor objects using unreal's hot reload mechanisms.
		if (!GIsEditor || HasAngelscriptGameWorld())
		{
			CheckForHotReload(ECompileType::SoftReloadOnly);
		}
		else
		{
			CheckForHotReload(ECompileType::FullReload);
		}
	}
#endif

#if WITH_AS_DEBUGSERVER
	if(DebugServer != nullptr)
		DebugServer->Tick();
#endif

	// If this is ever not null during this tick, something changed
	// the world context without resetting it. Very bad
	UE_CLOG(GAmbientWorldContext != nullptr, Angelscript, Fatal, TEXT("Angelscript world context was improperly restored after use!"));
}

bool FAngelscriptEngine::ShouldTick() const
{
	return Engine != nullptr;
}

void FAngelscriptEngine::CheckForFileChanges()
{
	ensure(bUseHotReloadCheckerThread
		|| PackagedRuntimeReloadMode !=
			EAngelscriptPackagedRuntimeReloadMode::Disabled);

#if AS_PRINT_STATS
	double StartCompute = FPlatformTime::Seconds();
#endif

	// Clear any previous data we had
	FileChangesDetectedForReload.Empty();

	// Check all files in script directory for hot reload need
	auto& FileManager = IFileManager::Get();

	TArray<FFilenamePair> Filenames;
	FindAllScriptFilenames(Filenames);
	TSet<FString> SeenSourceStateKeys;
	SeenSourceStateKeys.Reserve(Filenames.Num());

	for (FFilenamePair& Filename : Filenames)
	{
		const FAngelscriptSource Source = AngelscriptEngineSourceProvider_Private::MakeSourceFromFilenamePair(Filename);

		FAngelscriptSourceState SourceState;
		const bool bHasSourceState = Dependencies.SourceProvider.IsValid()
			&& Dependencies.SourceProvider->QuerySourceState(Source, SourceState);
		const FString SourceStateKey = MakeSourceStateKey(Filename);
		SeenSourceStateKeys.Add(SourceStateKey);

		FHotReloadState* FileState = FileHotReloadState.Find(SourceStateKey);
		if (FileState == nullptr)
		{
			// File didn't exist before, so definitely hot reload it
			FileChangesDetectedForReload.Add(Filename);

			FHotReloadState NewState;
			if (bHasSourceState)
			{
				NewState.LastChange = SourceState.Timestamp;
				NewState.ContentHash = SourceState.ContentHash;
				NewState.bHasContentHash = SourceState.bHasContentHash;
			}
			else
			{
				NewState.LastChange = FileManager.GetTimeStamp(*Filename.AbsolutePath);
			}
			NewState.Filename = Filename;
			FileHotReloadState.Add(SourceStateKey, NewState);
		}
		else if (bHasSourceState)
		{
			const bool bHasComparableHash = FileState->bHasContentHash && SourceState.bHasContentHash;
			const bool bShouldReload = bHasComparableHash
				? FileState->ContentHash != SourceState.ContentHash
				: FileState->LastChange != SourceState.Timestamp;
			if (bShouldReload)
			{
				FileChangesDetectedForReload.Add(Filename);
			}

			FileState->LastChange = SourceState.Timestamp;
			FileState->ContentHash = SourceState.ContentHash;
			FileState->bHasContentHash = SourceState.bHasContentHash;
			FileState->Filename = Filename;
		}
		else
		{
			const FDateTime FileTime = FileManager.GetTimeStamp(*Filename.AbsolutePath);
			if (FileTime != FileState->LastChange)
			{
				// File on disk is newer, queue reload
				FileChangesDetectedForReload.Add(Filename);
				FileState->LastChange = FileTime;
			}
			FileState->Filename = Filename;
		}
	}

	TArray<FString> MissingSourceStateKeys;
	for (const TPair<FString, FHotReloadState>& Pair : FileHotReloadState)
	{
		if (!SeenSourceStateKeys.Contains(Pair.Key))
		{
			FileDeletionsDetectedForReload.AddUnique(Pair.Value.Filename);
			MissingSourceStateKeys.Add(Pair.Key);
		}
	}
	for (const FString& MissingKey : MissingSourceStateKeys)
	{
		FileHotReloadState.Remove(MissingKey);
	}

	if (!FileChangesDetectedForReload.IsEmpty()
		|| !FileDeletionsDetectedForReload.IsEmpty())
	{
		LastFileChangeDetectedTime = FPlatformTime::Seconds();
	}

#if AS_PRINT_STATS
	double EndCompute = FPlatformTime::Seconds();
	if (FileChangesDetectedForReload.Num() != 0
		|| FileDeletionsDetectedForReload.Num() != 0)
	{
		UE_LOG(Angelscript, Log, TEXT("scanning for changed files took %.3f ms"), (EndCompute - StartCompute) * 1000);
	}
#endif
}


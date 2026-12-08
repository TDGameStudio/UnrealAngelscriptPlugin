#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptEngineInternal.h"

#include "AngelscriptBinds.h"
#include "AngelscriptBindsInternal.h"
#include "AngelscriptPerformanceStats.h"
#include "AngelscriptSettings.h"
#include "AngelscriptSourceProvider.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "ClassGenerator/ASClass.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "ModuleCache/AngelscriptModuleCachePlanner.h"
#include "ModuleCache/AngelscriptModuleCacheStore.h"
#include "ModuleCache/AngelscriptModuleCacheWriter.h"
#include "ModuleCache/AngelscriptModuleDescCodec.h"
#include "UObject/Package.h"
#include "UObject/MetaData.h"

#if WITH_AS_DEBUGSERVER
#include "Debugging/AngelscriptDebugServer.h"
#endif

#include "StartAngelscriptHeaders.h"
#include "as_bytecode_image.h"
#include "as_bytecode_image_codec.h"
#include "as_definitions.h"
#include "as_definitions_codec.h"
#include "as_engine_compile_registration.h"
#include "as_module.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_type_context.h"
#include "EndAngelscriptHeaders.h"

bool FAngelscriptEngine::ResolveModuleCacheEnabled() const
{
	if (RuntimeConfig.Purpose == EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		// StaticJIT generation requires fresh source/AST compilation to freeze StaticJITGenerationSnapshot.
		return false;
	}
	if (StartupRequest.bEnableModuleCache.IsSet())
	{
		return StartupRequest.bEnableModuleCache.GetValue();
	}
	if (!StartupRequest.InMemorySources.IsEmpty())
	{
		// In-memory sources are transient and must not read/write the project disk cache unless explicitly opted in.
		return false;
	}
	if (GIsAutomationTesting)
	{
		// Keep isolated Editor Automation tests independent of cross-test disk cache unless explicitly opted in.
		return false;
	}
	if (!UE::Angelscript::ModuleCache::FModuleCacheStore::IsCacheEnabledByGlobalConfig())
	{
		return false;
	}
	const UAngelscriptSettings* Settings = GetDefault<UAngelscriptSettings>();
	return Settings ? Settings->bEnableModuleCache : true;
}

bool FAngelscriptEngine::BuildRuntimeModuleCacheStoreConfig(
	UE::Angelscript::ModuleCache::FModuleCacheStoreConfig& OutConfig,
	FString& OutDiagnostic) const
{
	using namespace UE::Angelscript::ModuleCache;

	check(bRuntimeContext && Engine);
	FString HostDiagnostic;
	if (!FAngelscriptBind::EnsureSharedDefinitionsCollection(HostDiagnostic))
	{
		OutDiagnostic = HostDiagnostic.IsEmpty() ? TEXT("Process host capture failed.") : HostDiagnostic;
		return false;
	}
	const UE::Angelscript::Private::FAngelscriptBindCollection* Host = FAngelscriptBind::GetSharedDefinitionsCollection();
	const asCDefinitions* HostGraph = Host ? Host->GetSharedDefinitions() : nullptr;
	if (!HostGraph || HostGraph->GetState() != asEDefinitionState::Frozen)
	{
		OutDiagnostic = TEXT("HostProcess graph is not frozen.");
		return false;
	}

	const UAngelscriptSettings* Settings = GetDefault<UAngelscriptSettings>();
	const bool bOptimizeByteCode = Settings ? Settings->bOptimizeByteCode : false;

	FCompatFingerprintInput CompatInput;
	CompatInput.HostDefinitions = HostGraph;
	CompatInput.bOptimizeByteCode = bOptimizeByteCode;
	CompatInput.bFloatIsFloat64 = HostGraph->GetOptions().FloatIsFloat64;
	CompatInput.bExpandDefaultArrayToTemplate = HostGraph->GetOptions().ExpandDefaultArrayToTemplate;
	CompatInput.bIncludeJITInstructions = Engine->GetEngineProperty(asEP_INCLUDE_JIT_INSTRUCTIONS) != 0;
	if (Settings)
	{
		CompatInput.ActivePreprocessorDefines = Settings->PreprocessorFlags;
	}
#if WITH_EDITOR
	CompatInput.ActivePreprocessorDefines.AddUnique(TEXT("EDITOR"));
#endif
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	CompatInput.ActivePreprocessorDefines.AddUnique(TEXT("TEST"));
#endif

	const FCompatFingerprint Compat = FModuleCacheStore::ComputeCompatFingerprint(CompatInput);

	OutConfig = FModuleCacheStoreConfig{};
	OutConfig.WritableOverlayRoot = !StartupRequest.CacheOverlayRootOverride.IsEmpty()
		? StartupRequest.CacheOverlayRootOverride
		: FModuleCacheStore::GetDefaultWritableOverlayRoot();
	OutConfig.ReadOnlyCookedBaseRoot = !StartupRequest.CookedCacheBaseRootOverride.IsEmpty()
		? StartupRequest.CookedCacheBaseRootOverride
		: FModuleCacheStore::GetDefaultCookedBaseRoot();
	OutConfig.Compat = Compat;
	OutConfig.bAllowWrites = StartupRequest.bAllowCacheWrites;
	return true;
}

bool FAngelscriptEngine::CompileRuntimeModulesFromCacheAndSources(
	const TArray<FAngelscriptSource>& Sources,
	const TMap<FString, FAngelscriptHash256>& SourceHashes,
	const TMap<FString, TPair<int64, int64>>& SourceFileStats,
	const UE::Angelscript::ModuleCache::FModuleCacheIndex* PreloadedIndex,
	const UE::Angelscript::ModuleCache::FModuleCacheStoreConfig* PrebuiltStoreConfig,
	IAngelscriptSourceProvider& Provider,
	const FString& PackageName,
	TFunctionRef<void()> OnPublishing,
	FString& OutDiagnostic,
	int32& OutPublishedCount)
{
	using namespace UE::Angelscript::ModuleCache;

	check(bRuntimeContext && Engine);
	OutPublishedCount = 0;
	LastModuleCacheStats = FModuleCacheStats{};

	FModuleCacheStoreConfig StoreConfig;
	if (PrebuiltStoreConfig != nullptr)
	{
		StoreConfig = *PrebuiltStoreConfig;
	}
	else if (!BuildRuntimeModuleCacheStoreConfig(StoreConfig, OutDiagnostic))
	{
		return false;
	}

	const UE::Angelscript::Private::FAngelscriptBindCollection* Host = FAngelscriptBind::GetSharedDefinitionsCollection();
	const asCDefinitions* HostGraph = Host ? Host->GetSharedDefinitions() : nullptr;
	if (!HostGraph || HostGraph->GetState() != asEDefinitionState::Frozen)
	{
		OutDiagnostic = TEXT("HostProcess graph is not frozen.");
		return false;
	}

	const FCompatFingerprint Compat = StoreConfig.Compat;

	FModuleCacheStore Store(StoreConfig);
	if (StartupRequest.CacheOverlayRootOverride.IsEmpty() && StoreConfig.bAllowWrites)
	{
		FModuleCacheStore::PruneStaleCompatDirsAsync(StoreConfig.WritableOverlayRoot, Compat.ToShortDirName(), 14);
	}

	const FModuleCacheIndex CachedIndex = PreloadedIndex != nullptr ? *PreloadedIndex : Store.LoadMergedIndex();
	const TMap<FString, FModuleSourceGroup> CurrentGroups = FModuleCachePlanner::GroupSourcesByModule(Sources, SourceHashes, &SourceFileStats);
	LastModuleCacheStats.TotalModules = CurrentGroups.Num();

	FStaticCachePlan Plan = FModuleCachePlanner::PlanStatic(CurrentGroups, CachedIndex);

	// 1. Pre-decode and verify all candidate hit modules in parallel (disk read + DescCodec + ByteCodeCodec + Verifier).
	TArray<FString> CandidateHitNames;
	CandidateHitNames.Reserve(Plan.CleanCandidateHits.Num() + Plan.EarlyCutoffCandidates.Num());
	for (const FString& Name : Plan.CleanCandidateHits) CandidateHitNames.Add(Name);
	for (const FString& Name : Plan.EarlyCutoffCandidates) CandidateHitNames.Add(Name);

	TMap<FString, FPreDecodedModuleArtifact> PreDecodedHits;
	FModuleCachePlanner::PreDecodeAndVerifyParallel(Store, CandidateHitNames, PreDecodedHits, LastModuleCacheStats.DecodeVerifyMs);

	for (const FString& Name : CandidateHitNames)
	{
		const FPreDecodedModuleArtifact* Decoded = PreDecodedHits.Find(Name);
		if (!Decoded || !Decoded->bValid)
		{
			UE_LOG(Angelscript, Warning, TEXT("ModuleCache: invalid or unreadable cache artifact for '%s'; falling back to source compile."), *Name);
			Plan.DirectMissModules.Add(Name);
			++LastModuleCacheStats.FallbackModules;
		}
	}

	// 2. Execute topological waves: decode+link hits, compile misses with early cutoff.
	FAngelscriptEngineScope Scope(*this);
	FMemMark MemoryMark(FMemStack::Get());
	Engine->BeginTemplateInstanceBuildTracking();
	Engine->deferValidationOfTemplateTypes = true;
	Engine->deferCalculatingTemplateSize = true;
	Engine->RequestBuild();
	Engine->PrepareEngine();

	TArray<asCDefinitions*> AttachedScriptSets;
	TMap<FString, const asCDefinitions*> AllScriptDefsByName;
	TMap<FString, FModuleCacheHeader> FinalHeadersByName;
	TMap<FString, FModuleCacheHeader> RecompiledHeadersByName;
	TSet<FString> AccumulatedDeltaTopLevelNames = Plan.DeletedTopLevelNames;
	TArray<TSharedRef<FAngelscriptModuleDesc>> AllPublishedModules;
	TArray<FModuleCacheArtifact> ArtifactsToWrite;

	bool bWavesSucceeded = true;
	const int32 TotalWorkers = FAngelscriptThreadingPolicy::ResolveCompilerWorkerCount();
	const auto SharedWaveTypeContext = AngelscriptEngineBuilderJoin_Private::GetOrCreateEngineTypeContext(HostGraph, *Engine);

	for (const TArray<FString>& Wave : Plan.TopologicalWaves)
	{
		TArray<FString> WaveHits;
		TArray<FString> WaveMisses;

		for (const FString& ModuleName : Wave)
		{
			const FPreDecodedModuleArtifact* PreDecoded = PreDecodedHits.Find(ModuleName);
			const bool bEligibleHit = !Plan.DirectMissModules.Contains(ModuleName)
				&& PreDecoded && PreDecoded->bValid
				&& FModuleCachePlanner::CanModuleEarlyCutoff(
					PreDecoded->Artifact.Header,
					RecompiledHeadersByName,
					Plan.DeletedModules,
					AccumulatedDeltaTopLevelNames);

			if (bEligibleHit)
			{
				WaveHits.Add(ModuleName);
			}
			else
			{
				WaveMisses.Add(ModuleName);
			}
		}

		// 2a. Decode & commit WaveHits (definitions decode in parallel against read-only PriorWaveDeps; register/link serially).
		if (!WaveHits.IsEmpty())
		{
			TArray<asCDefinitions*> PriorWaveDeps;
			PriorWaveDeps.Reserve(1 + AttachedScriptSets.Num());
			PriorWaveDeps.Add(const_cast<asCDefinitions*>(HostGraph));
			for (asCDefinitions* Upstream : AttachedScriptSets)
			{
				PriorWaveDeps.Add(Upstream);
			}

			TArray<TUniquePtr<asCDefinitions>> DecodedDefsArray;
			DecodedDefsArray.SetNum(WaveHits.Num());
			TArray<bool> DecodedOk;
			DecodedOk.Init(false, WaveHits.Num());

			const double DecodeDefsStart = FPlatformTime::Seconds();
			auto DecodeDefsOne = [&](int32 Slot)
			{
				const FPreDecodedModuleArtifact& Pre = PreDecodedHits[WaveHits[Slot]];
				const asEDefinitionsCodecStatus Status = asCDefinitionsCodec::Decode(
					Pre.Artifact.DefinitionsBytes,
					PriorWaveDeps,
					DecodedDefsArray[Slot]);
				DecodedOk[Slot] = (Status == asEDefinitionsCodecStatus::Succeeded && DecodedDefsArray[Slot].IsValid());
			};

			if (TotalWorkers > 1 && WaveHits.Num() > 1)
			{
				ParallelFor(WaveHits.Num(), DecodeDefsOne, EParallelForFlags::Unbalanced);
			}
			else
			{
				for (int32 Slot = 0; Slot < WaveHits.Num(); ++Slot)
				{
					DecodeDefsOne(Slot);
				}
			}
			LastModuleCacheStats.DecodeVerifyMs += (FPlatformTime::Seconds() - DecodeDefsStart) * 1000.0;

			const double LinkStart = FPlatformTime::Seconds();
			TArray<asSDeferredByteCodeLink> CachedDeferredByteCodes;
			CachedDeferredByteCodes.Reserve(WaveHits.Num());
			for (int32 Slot = 0; Slot < WaveHits.Num(); ++Slot)
			{
				const FString& ModuleName = WaveHits[Slot];
				FPreDecodedModuleArtifact& Pre = PreDecodedHits[ModuleName];
				if (!DecodedOk[Slot])
				{
					UE_LOG(Angelscript, Warning, TEXT("ModuleCache: asCDefinitionsCodec::Decode failed for '%s'; falling back to source compile."), *ModuleName);
					++LastModuleCacheStats.FallbackModules;
					WaveMisses.Add(ModuleName);
					continue;
				}

				// Relocate cached Code section AbsoluteFilename/VirtualPath to the live workspace's Sources
				// so cached .asmod artifacts remain 100% relocatable across machines and directories.
				if (const FModuleSourceGroup* LiveGroup = CurrentGroups.Find(ModuleName))
				{
					for (FAngelscriptModuleDesc::FCodeSection& Section : Pre.ModuleDesc->Code)
					{
						for (int32 SrcIdx : LiveGroup->SourceIndices)
						{
							const FAngelscriptSource& LiveSrc = Sources[SrcIdx];
							const FString LiveRel = !LiveSrc.RelativeFilename.IsEmpty() ? LiveSrc.RelativeFilename : LiveSrc.Path;
							if (Section.RelativeFilename == LiveRel)
							{
								Section.AbsoluteFilename = LiveSrc.AbsoluteFilename;
								if (!LiveSrc.VirtualPath.ToString().IsEmpty())
								{
									Section.VirtualPath = LiveSrc.VirtualPath.ToString();
								}
								break;
							}
						}
					}
				}

				asCDefinitions* RegisteredDefs = nullptr;
				FString CommitErr;
				if (!AngelscriptEngineBuilderJoin_Private::CommitCachedModuleArtifact(
					*Engine,
					HostGraph,
					*Pre.ModuleDesc,
					MoveTemp(DecodedDefsArray[Slot]),
					MoveTemp(Pre.ByteCode),
					CommitErr,
					RegisteredDefs,
					&CachedDeferredByteCodes))
				{
					OutDiagnostic = CommitErr;
					bWavesSucceeded = false;
					break;
				}

				AttachedScriptSets.AddUnique(RegisteredDefs);
				AllScriptDefsByName.Add(ModuleName, RegisteredDefs);
				FinalHeadersByName.Add(ModuleName, Pre.Artifact.Header);
				AllPublishedModules.Add(Pre.ModuleDesc.ToSharedRef());

				if (Pre.bFromOverlay) ++LastModuleCacheStats.HitFromOverlay;
				else ++LastModuleCacheStats.HitFromCookedBase;
				if (Plan.EarlyCutoffCandidates.Contains(ModuleName)) ++LastModuleCacheStats.EarlyCutoffHits;
			}
			if (bWavesSucceeded)
			{
				for (asSDeferredByteCodeLink& DeferredLink : CachedDeferredByteCodes)
				{
					const asERegistrationResult LinkResult = asCEngineCompileRegistration::LinkDeferredByteCode(
						*Engine, MoveTemp(DeferredLink));
					if (LinkResult != asERegistrationResult::Succeeded)
					{
						OutDiagnostic = FString::Printf(TEXT("Cached module deferred bytecode link failed: %d"), int32(LinkResult));
						bWavesSucceeded = false;
						break;
					}
				}
				if (bWavesSucceeded)
				{
					for (const FString& ModuleName : WaveHits)
					{
						if (const FPreDecodedModuleArtifact* PrePtr = PreDecodedHits.Find(ModuleName); PrePtr && PrePtr->ModuleDesc.IsValid())
						{
							AngelscriptEngineBuilderJoin_Private::PatchVirtualPathScriptSectionIndices(
								*Engine, *PrePtr->ModuleDesc, AngelscriptEngineBuilderJoin_Private::ScriptSetFromHost(*PrePtr->ModuleDesc));
						}
					}
				}
			}
			LastModuleCacheStats.LinkRegisterMs += (FPlatformTime::Seconds() - LinkStart) * 1000.0;

			if (!bWavesSucceeded)
			{
				break;
			}
		}

		// 2b. Build raw module shells & compile WaveMisses via single-pass asCBuilder (reusing AttachedScriptSets from prior/current hit waves).
		if (!WaveMisses.IsEmpty())
		{
			const double CompileStart = FPlatformTime::Seconds();
			TArray<FAngelscriptRawModuleBuildInput> RawInputs;
			for (const FString& ModuleName : WaveMisses)
			{
				const FModuleSourceGroup& Group = CurrentGroups[ModuleName];
				for (int32 SrcIdx : Group.SourceIndices)
				{
					RawInputs.Add(FAngelscriptRawModuleBuildInput{ &Sources[SrcIdx], false });
				}
			}
			TArray<TSharedRef<FAngelscriptModuleDesc>> MissedModules;
			FString ShellError;
			if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
				RawInputs, &Provider, MissedModules, ShellError))
			{
				OutDiagnostic = TEXT("Source load failed: ") + ShellError;
				bWavesSucceeded = false;
				break;
			}
			FString FailureFilename;
			TArray<asCDefinitions*> UpdatedAttachedSets;
			struct FCapturedMissedModule
			{
				const FAngelscriptModuleDesc* Desc = nullptr;
				const asCDefinitions* Defs = nullptr;
				AngelscriptEngineBuilderJoin_Private::FBuiltByteCodeCapture ByteCodeCapture;
			};
			TArray<FCapturedMissedModule> CapturedMissedModules;
			CapturedMissedModules.Reserve(MissedModules.Num());

			const bool bBuilt = AngelscriptEngineBuilderJoin_Private::CompileInitialModulesThroughBuilder(
				*Engine,
				MissedModules,
				/*bReplaceExisting=*/ false,
				TempNameIndex,
				OutDiagnostic,
				&FailureFilename,
				/*ObserveStage=*/ {},
				AttachedScriptSets,
				[&](const FAngelscriptModuleDesc& CommittedDesc,
					const asCDefinitions& CommittedDefs,
					AngelscriptEngineBuilderJoin_Private::FBuiltByteCodeCapture&& ByteCodeCapture)
				{
					AllScriptDefsByName.Add(CommittedDesc.ModuleName, &CommittedDefs);
					CapturedMissedModules.Add(FCapturedMissedModule{ &CommittedDesc, &CommittedDefs, MoveTemp(ByteCodeCapture) });
				},
				&UpdatedAttachedSets,
				SharedWaveTypeContext);
			LastModuleCacheStats.CompileMs += (FPlatformTime::Seconds() - CompileStart) * 1000.0;

			if (!bBuilt)
			{
				const FString CompileDiagnostics = FormatDiagnostics();
				if (!CompileDiagnostics.IsEmpty()) OutDiagnostic += TEXT("\n") + CompileDiagnostics;
				if (!FailureFilename.IsEmpty()) OutDiagnostic = FailureFilename + TEXT(": ") + OutDiagnostic;
				bWavesSucceeded = false;
				break;
			}

			// Pass 1: pre-populate export summaries for all newly compiled modules in this wave
			// so reverse-alphabetical and mutual cross-module references resolve exact provider digests.
			for (const FCapturedMissedModule& Cap : CapturedMissedModules)
			{
				if (!Cap.Desc || !Cap.Defs) continue;
				AS_NAMESPACE_QUALIFIER asSDefinitionsExportSummary ExportSummary;
				if (AS_NAMESPACE_QUALIFIER asCDefinitionsCodec::ComputeExportSummary(*Cap.Defs, ExportSummary)
					== AS_NAMESPACE_QUALIFIER asEDefinitionsCodecStatus::Succeeded)
				{
					FModuleCacheHeader PreHeader;
					PreHeader.ModuleName = Cap.Desc->ModuleName;
					PreHeader.ExportedInterfaceHash = ExportSummary.InterfaceHash;
					PreHeader.TopLevelSymbolNames = MoveTemp(ExportSummary.TopLevelSymbolNames);
					PreHeader.ExportedSymbolContracts = MoveTemp(ExportSummary.SymbolContractDigests);
					FinalHeadersByName.Add(Cap.Desc->ModuleName, MoveTemp(PreHeader));
				}
			}

			// Pass 2: build complete FModuleCacheArtifact with accurate ResolvedDependencies and SymbolRequirements.
			for (FCapturedMissedModule& Cap : CapturedMissedModules)
			{
				if (!Cap.Desc || !Cap.Defs) continue;
				if (const FModuleSourceGroup* Group = CurrentGroups.Find(Cap.Desc->ModuleName))
				{
					FModuleCacheArtifact NewArtifact;
					if (FModuleCachePlanner::BuildModuleCacheArtifactFromCapturedByteCode(
						Compat,
						*Group,
						*Cap.Desc,
						*Cap.Defs,
						MoveTemp(Cap.ByteCodeCapture.EncodedBytes),
						Cap.ByteCodeCapture.Requirements,
						AllScriptDefsByName,
						FinalHeadersByName,
						NewArtifact))
					{
						if (const FModuleCacheHeader* OldHeader = CachedIndex.Modules.Find(Cap.Desc->ModuleName))
						{
							const TSet<FString> Delta = FModuleCachePlanner::ComputeDeltaTopLevelNames(
								OldHeader->TopLevelSymbolNames,
								NewArtifact.Header.TopLevelSymbolNames);
							AccumulatedDeltaTopLevelNames.Append(Delta);
						}
						else
						{
							const TSet<FString> Delta = FModuleCachePlanner::ComputeDeltaTopLevelNames(
								{},
								NewArtifact.Header.TopLevelSymbolNames);
							AccumulatedDeltaTopLevelNames.Append(Delta);
						}
						FinalHeadersByName.Add(Cap.Desc->ModuleName, NewArtifact.Header);
						RecompiledHeadersByName.Add(Cap.Desc->ModuleName, NewArtifact.Header);
						ArtifactsToWrite.Add(MoveTemp(NewArtifact));
					}
				}
			}

			AttachedScriptSets = MoveTemp(UpdatedAttachedSets);
			LastModuleCacheStats.CompiledModules += MissedModules.Num();
			AllPublishedModules.Append(MissedModules);
		}
	}

	Engine->deferValidationOfTemplateTypes = false;
	Engine->deferCalculatingTemplateSize = false;
	Engine->BuildCompleted();
	Engine->EndTemplateInstanceBuildTracking();

	if (!bWavesSucceeded)
	{
		return false;
	}

	// 3. Publish all modules through UE ClassGen (CompileInitialModulesThroughBuilder skips them since ScriptModule != nullptr).
	if (!CompileRuntimeModules(AllPublishedModules, PackageName, OnPublishing, OutDiagnostic))
	{
		return false;
	}

	OutPublishedCount = AllPublishedModules.Num();
	ActiveModuleCacheCompat = Compat;
	ActiveModuleCacheHeaders = FinalHeadersByName;
	PopulateModuleDependencyIndexFromCacheHeaders(FinalHeadersByName);

	// 4. Persist newly compiled artifacts + remove deleted overlay entries into ModuleCache.aspack.
	if (StoreConfig.bAllowWrites && (!ArtifactsToWrite.IsEmpty() || !Plan.DeletedModules.IsEmpty() || CachedIndex.Modules.Num() != FinalHeadersByName.Num()))
	{
		LastModuleCacheStats.WrittenModules = ArtifactsToWrite.Num();

		FModuleCacheWriteBatch WriteBatch;
		WriteBatch.StoreConfig = StoreConfig;
		WriteBatch.UpdatedArtifacts = MoveTemp(ArtifactsToWrite);
		WriteBatch.DeletedModules = Plan.DeletedModules.Array();
		if (HostGraph && !IFileManager::Get().FileExists(*Store.GetOverlayPackPath()))
		{
			// Retain immutable HostGraph lease so HostSnapshot encoding runs off the main thread.
			WriteBatch.OptionalHostGraphLease = MakeShared<asCDefinitionGraphLease, ESPMode::ThreadSafe>(const_cast<asCDefinitions*>(HostGraph)->RetainGraph());
		}

		GetOrCreateAsyncModuleCacheWriter().Enqueue(MoveTemp(WriteBatch), StartupRequest.bSynchronousCacheWrite);
	}

	UE_LOG(Angelscript, Log,
		TEXT("ModuleCache[%s]: total=%d hit(overlay=%d,cooked=%d,earlyCutoff=%d) compiled=%d fallback=%d written=%d (decode=%.1fms compile=%.1fms link=%.1fms)"),
		*Compat.ToShortDirName(),
		LastModuleCacheStats.TotalModules,
		LastModuleCacheStats.HitFromOverlay,
		LastModuleCacheStats.HitFromCookedBase,
		LastModuleCacheStats.EarlyCutoffHits,
		LastModuleCacheStats.CompiledModules,
		LastModuleCacheStats.FallbackModules,
		LastModuleCacheStats.WrittenModules,
		LastModuleCacheStats.DecodeVerifyMs,
		LastModuleCacheStats.CompileMs,
		LastModuleCacheStats.LinkRegisterMs);

	return true;
}

void FAngelscriptEngine::PopulateModuleDependencyIndexFromCacheHeaders(
	const TMap<FString, UE::Angelscript::ModuleCache::FModuleCacheHeader>& HeadersByName)
{
	ModuleDependencyIndex.Reset();

	TMap<const asCDefinitions*, FString> DefsToModuleName;
	TMap<FString, const asCDefinitions*> ModuleToDefs;
	for (const TSharedRef<FAngelscriptModuleDesc>& ActiveMod : GetActiveModules())
	{
		if (ActiveMod->RuntimeDefinitions.IsValid() && ActiveMod->RuntimeDefinitions->Get())
		{
			const asCDefinitions* Defs = ActiveMod->RuntimeDefinitions->Get();
			DefsToModuleName.Add(Defs, ActiveMod->ModuleName);
			ModuleToDefs.Add(ActiveMod->ModuleName, Defs);
		}
	}

	for (const TPair<FString, UE::Angelscript::ModuleCache::FModuleCacheHeader>& Pair : HeadersByName)
	{
		TSet<FString> LayoutDeps;
		TSet<AS_NAMESPACE_QUALIFIER asSStableKey> ExportedLayoutKeys;
		if (const asCDefinitions* const* FoundDefs = ModuleToDefs.Find(Pair.Key))
		{
			FAngelscriptModuleDependencyIndex::ExtractLayoutMetadata(
				**FoundDefs, DefsToModuleName, LayoutDeps, ExportedLayoutKeys);
		}
		ModuleDependencyIndex.UpsertModule(Pair.Value, MoveTemp(LayoutDeps), MoveTemp(ExportedLayoutKeys));
	}
}

void FAngelscriptEngine::UpdateModuleDependencyIndex(
	const TArray<TSharedRef<FAngelscriptModuleDesc>>& CompiledModules,
	const TArray<FString>& RemovedModules,
	const TArray<FAngelscriptSource>* Sources,
	const TMap<FString, FAngelscriptHash256>* SourceHashes)
{
	using namespace UE::Angelscript::ModuleCache;

	for (const FString& Removed : RemovedModules)
	{
		ModuleDependencyIndex.RemoveModule(Removed);
		PendingDependencyRequirements.Remove(Removed);
	}

	if (CompiledModules.IsEmpty())
	{
		return;
	}

	TMap<FString, FModuleSourceGroup> CurrentGroups;
	if (Sources != nullptr && SourceHashes != nullptr)
	{
		CurrentGroups = FModuleCachePlanner::GroupSourcesByModule(*Sources, *SourceHashes);
	}

	TMap<FString, const asCDefinitions*> AllScriptDefsByName;
	TMap<const asCDefinitions*, FString> DefsToModuleName;
	for (const TSharedRef<FAngelscriptModuleDesc>& ActiveMod : GetActiveModules())
	{
		if (ActiveMod->RuntimeDefinitions.IsValid() && ActiveMod->RuntimeDefinitions->Get())
		{
			const asCDefinitions* Defs = ActiveMod->RuntimeDefinitions->Get();
			AllScriptDefsByName.Add(ActiveMod->ModuleName, Defs);
			DefsToModuleName.Add(Defs, ActiveMod->ModuleName);
		}
	}

	// Pass 1: build export summaries for all freshly compiled modules so mutual references
	// and intra-batch dependencies resolve exact ExportedInterfaceHash / ContractDigests.
	TMap<FString, FModuleCacheHeader> WorkingHeaders = ModuleDependencyIndex.GetAllHeaders();
	TMap<FString, FModuleSourceGroup> ResolvedGroups;
	ResolvedGroups.Reserve(CompiledModules.Num());

	for (const TSharedRef<FAngelscriptModuleDesc>& Mod : CompiledModules)
	{
		if (Mod->bCompileError || Mod->bModuleSwapInError)
		{
			continue;
		}
		const asCDefinitions* Defs = (Mod->RuntimeDefinitions.IsValid() ? Mod->RuntimeDefinitions->Get() : nullptr);
		if (!Defs)
		{
			continue;
		}
		FModuleSourceGroup Group;
		if (const FModuleSourceGroup* FoundGroup = CurrentGroups.Find(Mod->ModuleName))
		{
			Group = *FoundGroup;
		}
		else
		{
			Group.ModuleName = Mod->ModuleName;
			for (const FAngelscriptModuleDesc::FCodeSection& Section : Mod->Code)
			{
				FSourceFileHashEntry Entry;
				Entry.RelativePath = Section.RelativeFilename;
				Group.SourceFileHashes.Add(MoveTemp(Entry));
			}
			Group.SourceFileHashes.Sort([](const FSourceFileHashEntry& A, const FSourceFileHashEntry& B)
			{
				return A.RelativePath.Compare(B.RelativePath, ESearchCase::CaseSensitive) < 0;
			});
		}
		ResolvedGroups.Add(Mod->ModuleName, Group);

		AS_NAMESPACE_QUALIFIER asSDefinitionsExportSummary Summary;
		if (AS_NAMESPACE_QUALIFIER asCDefinitionsCodec::ComputeExportSummary(*Defs, Summary)
			== AS_NAMESPACE_QUALIFIER asEDefinitionsCodecStatus::Succeeded)
		{
			FModuleCacheHeader PreHeader;
			PreHeader.ModuleName = Mod->ModuleName;
			PreHeader.ExportedInterfaceHash = Summary.InterfaceHash;
			PreHeader.TopLevelSymbolNames = MoveTemp(Summary.TopLevelSymbolNames);
			PreHeader.ExportedSymbolContracts = MoveTemp(Summary.SymbolContractDigests);
			WorkingHeaders.Add(Mod->ModuleName, MoveTemp(PreHeader));
		}
	}

	// Pass 2: build complete FModuleCacheHeader + layout metadata for every compiled module.
	for (const TSharedRef<FAngelscriptModuleDesc>& Mod : CompiledModules)
	{
		if (Mod->bCompileError || Mod->bModuleSwapInError)
		{
			continue;
		}
		const asCDefinitions* Defs = (Mod->RuntimeDefinitions.IsValid() ? Mod->RuntimeDefinitions->Get() : nullptr);
		const FModuleSourceGroup* Group = ResolvedGroups.Find(Mod->ModuleName);
		if (!Defs || !Group)
		{
			continue;
		}

		TConstArrayView<AS_NAMESPACE_QUALIFIER asSByteCodeRequirement> Reqs;
		if (const TSharedPtr<FPendingDependencyRequirements>* CapturedReqs = PendingDependencyRequirements.Find(Mod->ModuleName);
			CapturedReqs && CapturedReqs->IsValid())
		{
			Reqs = MakeArrayView((*CapturedReqs)->Requirements);
		}

		FModuleCacheHeader Header;
		if (FModuleCachePlanner::BuildModuleHeader(
			ActiveModuleCacheCompat,
			*Group,
			*Mod,
			*Defs,
			Reqs,
			AllScriptDefsByName,
			WorkingHeaders,
			Header))
		{
			TSet<FString> LayoutDeps;
			TSet<AS_NAMESPACE_QUALIFIER asSStableKey> ExportedLayoutKeys;
			FAngelscriptModuleDependencyIndex::ExtractLayoutMetadata(
				*Defs, DefsToModuleName, LayoutDeps, ExportedLayoutKeys);
			WorkingHeaders.Add(Mod->ModuleName, Header);
			ModuleDependencyIndex.UpsertModule(Header, MoveTemp(LayoutDeps), MoveTemp(ExportedLayoutKeys));
		}
		PendingDependencyRequirements.Remove(Mod->ModuleName);
	}
}

void FAngelscriptEngine::PersistReloadedModulesToCache(
	const TArray<FAngelscriptSource>& Sources,
	const TMap<FString, FAngelscriptHash256>& SourceHashes,
	const TArray<TSharedRef<FAngelscriptModuleDesc>>& CompiledModules,
	const TArray<FString>& RemovedModules)
{
	using namespace UE::Angelscript::ModuleCache;

	if (!ResolveModuleCacheEnabled() || !StartupRequest.bAllowCacheWrites || !ActiveModuleCacheCompat.IsValid())
	{
		PendingReloadCacheCaptures.Reset();
		return;
	}

	const TMap<FString, FModuleSourceGroup> CurrentGroups =
		FModuleCachePlanner::GroupSourcesByModule(Sources, SourceHashes);

	TMap<FString, const asCDefinitions*> AllScriptDefsByName;
	for (const TSharedRef<FAngelscriptModuleDesc>& ActiveMod : GetActiveModules())
	{
		if (ActiveMod->RuntimeDefinitions.IsValid() && ActiveMod->RuntimeDefinitions->Get())
		{
			AllScriptDefsByName.Add(ActiveMod->ModuleName, ActiveMod->RuntimeDefinitions->Get());
		}
	}

	for (const FString& Removed : RemovedModules)
	{
		ActiveModuleCacheHeaders.Remove(Removed);
	}

	TArray<FModuleCacheArtifact> ArtifactsToWrite;
	for (const TSharedRef<FAngelscriptModuleDesc>& Mod : CompiledModules)
	{
		TSharedPtr<FReloadCapturedModuleArtifact>* Captured = PendingReloadCacheCaptures.Find(Mod->ModuleName);
		const FModuleSourceGroup* Group = CurrentGroups.Find(Mod->ModuleName);
		const asCDefinitions* Defs = (Mod->RuntimeDefinitions.IsValid() ? Mod->RuntimeDefinitions->Get() : nullptr);
		if (!Captured || !Captured->IsValid() || !Group || !Defs)
		{
			continue;
		}
		FModuleCacheArtifact Artifact;
		TArray<uint8> ByteCodeCopy = (*Captured)->EncodedByteCode;
		if (FModuleCachePlanner::BuildModuleCacheArtifactFromCapturedByteCode(
			ActiveModuleCacheCompat,
			*Group,
			*Mod,
			*Defs,
			MoveTemp(ByteCodeCopy),
			(*Captured)->Requirements,
			AllScriptDefsByName,
			ActiveModuleCacheHeaders,
			Artifact))
		{
			if (!(*Captured)->EncodedModuleDesc.IsEmpty())
			{
				Artifact.ModuleDescBytes = (*Captured)->EncodedModuleDesc;
			}
			ActiveModuleCacheHeaders.Add(Mod->ModuleName, Artifact.Header);
			ArtifactsToWrite.Add(MoveTemp(Artifact));
		}
	}
	PendingReloadCacheCaptures.Reset();

	if (ArtifactsToWrite.IsEmpty() && RemovedModules.IsEmpty())
	{
		return;
	}

	FModuleCacheStoreConfig StoreConfig;
	StoreConfig.WritableOverlayRoot = !StartupRequest.CacheOverlayRootOverride.IsEmpty()
		? StartupRequest.CacheOverlayRootOverride
		: FModuleCacheStore::GetDefaultWritableOverlayRoot();
	StoreConfig.ReadOnlyCookedBaseRoot = !StartupRequest.CookedCacheBaseRootOverride.IsEmpty()
		? StartupRequest.CookedCacheBaseRootOverride
		: FModuleCacheStore::GetDefaultCookedBaseRoot();
	StoreConfig.Compat = ActiveModuleCacheCompat;
	StoreConfig.bAllowWrites = StartupRequest.bAllowCacheWrites;

	FModuleCacheWriteBatch WriteBatch;
	WriteBatch.StoreConfig = StoreConfig;
	WriteBatch.UpdatedArtifacts = MoveTemp(ArtifactsToWrite);
	WriteBatch.DeletedModules = RemovedModules;

	GetOrCreateAsyncModuleCacheWriter().Enqueue(MoveTemp(WriteBatch), StartupRequest.bSynchronousCacheWrite);
}

UE::Angelscript::ModuleCache::FAsyncModuleCacheWriter& FAngelscriptEngine::GetOrCreateAsyncModuleCacheWriter() const
{
	if (!AsyncModuleCacheWriter.IsValid())
	{
		AsyncModuleCacheWriter = MakeShared<UE::Angelscript::ModuleCache::FAsyncModuleCacheWriter, ESPMode::ThreadSafe>();
	}
	return *AsyncModuleCacheWriter;
}

void FAngelscriptEngine::FlushPendingCacheWrites() const
{
	if (AsyncModuleCacheWriter.IsValid())
	{
		AsyncModuleCacheWriter->Flush();
	}
}

bool FAngelscriptEngine::HasPendingCacheWrites() const
{
	return AsyncModuleCacheWriter.IsValid() && AsyncModuleCacheWriter->HasPendingWrites();
}

void FAngelscriptEngine::FlushPendingModuleCacheTasks() const
{
	FlushPendingCacheWrites();
}

bool FAngelscriptEngine::ExportCookedModuleCache(const FString& TargetCookedRoot, FString& OutError) const
{
	using namespace UE::Angelscript::ModuleCache;

	FlushPendingCacheWrites();

	if (!IsReady() || !ActiveModuleCacheCompat.IsValid())
	{
		OutError = TEXT("Engine is not ready or module cache compatibility fingerprint is unavailable.");
		return false;
	}
	if (TargetCookedRoot.IsEmpty())
	{
		OutError = TEXT("TargetCookedRoot cannot be empty.");
		return false;
	}

	FModuleCacheStoreConfig ReadConfig;
	ReadConfig.WritableOverlayRoot = !StartupRequest.CacheOverlayRootOverride.IsEmpty()
		? StartupRequest.CacheOverlayRootOverride
		: FModuleCacheStore::GetDefaultWritableOverlayRoot();
	ReadConfig.ReadOnlyCookedBaseRoot = !StartupRequest.CookedCacheBaseRootOverride.IsEmpty()
		? StartupRequest.CookedCacheBaseRootOverride
		: FModuleCacheStore::GetDefaultCookedBaseRoot();
	ReadConfig.Compat = ActiveModuleCacheCompat;
	ReadConfig.bAllowWrites = false;

	FModuleCacheStore ReaderStore(ReadConfig);
	const FString TargetCompatDir = FPaths::Combine(TargetCookedRoot, ActiveModuleCacheCompat.ToShortDirName());
	if (!IFileManager::Get().MakeDirectory(*TargetCompatDir, true))
	{
		OutError = TEXT("Failed to create cooked module cache directory: ") + TargetCompatDir;
		return false;
	}

	TArray<FModuleCacheArtifact> ExportedArtifacts;
	ExportedArtifacts.Reserve(ActiveModuleCacheHeaders.Num());
	for (const TPair<FString, FModuleCacheHeader>& Pair : ActiveModuleCacheHeaders)
	{
		FModuleCacheArtifact Art;
		if (!ReaderStore.ReadArtifact(Pair.Key, Art))
		{
			OutError = TEXT("Missing cached artifact for module during cook export: ") + Pair.Key;
			return false;
		}
		Art.Header.Compression = ECompressionKind::None;
		ExportedArtifacts.Add(MoveTemp(Art));
	}

	TArray<uint8> HostSnapshotBytes;
	ReaderStore.ReadHostSnapshot(HostSnapshotBytes);

	const FString TargetPackPath = FPaths::Combine(TargetCompatDir, FModuleCacheStore::PackFilename);
	if (!FModuleCacheStore::WriteCompactPackFile(TargetPackPath, ActiveModuleCacheCompat, ExportedArtifacts, HostSnapshotBytes))
	{
		OutError = TEXT("Failed to write cooked ModuleCache.aspack to: ") + TargetPackPath;
		return false;
	}

	return true;
}


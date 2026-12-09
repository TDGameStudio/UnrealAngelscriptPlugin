/*
   AngelscriptJITGenTests — isolated StaticJIT generation test module.
   Never compiles generated .jit.cpp files; generates dual-backend (Bytecode + TypedAST)
   artifacts from the unified AngelscriptTestCode corpus (curated D1-D11 + auto-discovered
   Language/Containers/Unreal corpus) into AngelscriptJITRunTests/Generated/
   using sharded .jit.cpp translation units, and writes JITTestHandoffManifest.json
   and JITCoverageReport.json for handoff to AngelscriptJITRunTests.
*/

#include "TestHarness.h"
#include "JITTestSuiteCatalog.h"

#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "HAL/IConsoleManager.h"
#include "StaticJIT/AngelscriptJITGeneratedFileStore.h"
#include "StaticJIT/AngelscriptJITGeneration.h"
#include "StaticJIT/AngelscriptStaticJITGenerationProfile.h"
#include "StaticJIT/AngelscriptStaticJITGenerationSnapshot.h"
#include "StaticJIT/AngelscriptStaticJITGenerator.h"
#include "StaticJIT/TypedASTJIT/AngelscriptTypedASTJITExecutionProfile.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Policies/PrettyJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_module.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

namespace StaticJITGenTestsPrivate
{
	struct FCorpusAdmissionSummary
	{
		AngelscriptJITTestCatalog::EJITCorpusProfile Profile = AngelscriptJITTestCatalog::EJITCorpusProfile::Default;
		bool bUsedPinnedCorpus = false;
		int32 CuratedCount = 0;
		int32 AdmittedLanguage = 0;
		int32 AdmittedGenerated = 0;
		int32 AdmittedContainers = 0;
		int32 AdmittedUnreal = 0;
		int32 SkippedStatic = 0;
		int32 SkippedCompileProbe = 0;
		TMap<FString, FString> ModuleToDomain;
	};

	static int32 ExtractFailingAutoFilenames(const FString& Diagnostic, TSet<FString>& OutBadFiles)
	{
		const int32 Before = OutBadFiles.Num();
		int32 SearchFrom = 0;
		while (true)
		{
			const int32 Pos = Diagnostic.Find(TEXT("JITAuto_"), ESearchCase::CaseSensitive, ESearchDir::FromStart, SearchFrom);
			if (Pos == INDEX_NONE)
			{
				break;
			}
			int32 End = Pos;
			while (End < Diagnostic.Len() && (FChar::IsAlnum(Diagnostic[End]) || Diagnostic[End] == TEXT('_') || Diagnostic[End] == TEXT('.')))
			{
				++End;
			}
			FString Token = Diagnostic.Mid(Pos, End - Pos);
			if (Token.EndsWith(TEXT(".as")))
			{
				OutBadFiles.Add(Token);
			}
			else if (!Token.Contains(TEXT(".")))
			{
				OutBadFiles.Add(Token + TEXT(".as"));
			}
			SearchFrom = End;
		}
		return OutBadFiles.Num() - Before;
	}

	static bool BuildFullCorpusInMemoryWithAdmission(
		TArray<FAngelscriptInMemorySource>& OutSources,
		TSet<FString>& OutQuarantinedFiles,
		TArray<FString>& OutCaseIds,
		FCorpusAdmissionSummary& OutSummary,
		FString& OutError)
	{
		OutSources.Reset();
		OutQuarantinedFiles.Reset();
		OutCaseIds.Reset();
		OutSummary = FCorpusAdmissionSummary{};
		OutSummary.Profile = AngelscriptJITTestCatalog::GetActiveCorpusProfile();

		const bool bPerfOnly = FPlatformMisc::GetEnvironmentVariable(TEXT("ANGELSCRIPT_JIT_PERF_ONLY")) == TEXT("1");

		// 1. Always build mandatory curated + D1-D12 + JITPerf scripts in memory (or Performance-only when ANGELSCRIPT_JIT_PERF_ONLY=1)
		TArray<FAngelscriptInMemorySource> CuratedSources;
		if (bPerfOnly)
		{
			TArray<AngelscriptJITTestCatalog::FCuratedTestCodeEntry> PerfEntries;
			for (const AngelscriptJITTestCatalog::FCuratedTestCodeEntry& Entry : AngelscriptJITTestCatalog::GetCuratedEntries())
			{
				if (FCString::Strcmp(Entry.SuiteId, TEXT("Performance")) == 0)
				{
					PerfEntries.Add(Entry);
					OutSummary.ModuleToDomain.Add(FPaths::GetBaseFilename(Entry.VirtualFilename), TEXT("Performance"));
					++OutSummary.CuratedCount;
				}
			}
			if (!AngelscriptJITTestCatalog::BuildEntriesInMemorySources(PerfEntries, CuratedSources, OutCaseIds, OutError))
			{
				return false;
			}
			OutSources = MoveTemp(CuratedSources);
			return true;
		}

		if (!AngelscriptJITTestCatalog::BuildCuratedInMemorySources(CuratedSources, OutCaseIds, OutError))
		{
			return false;
		}
		for (const AngelscriptJITTestCatalog::FCuratedTestCodeEntry& Entry : AngelscriptJITTestCatalog::GetCuratedEntries())
		{
			OutSummary.ModuleToDomain.Add(FPaths::GetBaseFilename(Entry.VirtualFilename), TEXT("Curated"));
			++OutSummary.CuratedCount;
		}

		if (FPlatformMisc::GetEnvironmentVariable(TEXT("ANGELSCRIPT_JIT_CURATED_ONLY")) == TEXT("1"))
		{
			OutSources = MoveTemp(CuratedSources);
			return true;
		}

		// 1b. Fast path: load pinned corpus manifest directly (zero dynamic admission probe!)
		const FString PinnedPath = AngelscriptJITTestCatalog::ResolvePinnedCorpusPath();
		const bool bRefreshPinned = FPlatformMisc::GetEnvironmentVariable(TEXT("ANGELSCRIPT_JIT_REFRESH_PINNED")) == TEXT("1");
		if (OutSummary.Profile == AngelscriptJITTestCatalog::EJITCorpusProfile::Default
			&& !bRefreshPinned
			&& FPaths::FileExists(PinnedPath))
		{
			TArray<AngelscriptJITTestCatalog::FAutoCorpusEntry> Pinned;
			if (!AngelscriptJITTestCatalog::LoadPinnedCorpusEntries(PinnedPath, Pinned, OutError))
			{
				return false;
			}
			OutSummary.bUsedPinnedCorpus = true;
			OutSources = MoveTemp(CuratedSources);
			OutSources.Reserve(OutSources.Num() + Pinned.Num());
			for (AngelscriptJITTestCatalog::FAutoCorpusEntry& Entry : Pinned)
			{
				FAngelscriptInMemorySource Mem;
				Mem.VirtualPath = Entry.VirtualFilename;
				Mem.SourceBytes = MoveTemp(Entry.SourceBytes);
				OutSources.Add(MoveTemp(Mem));
				OutCaseIds.Add(Entry.CaseId);
				const FString ModName = FPaths::GetBaseFilename(Entry.VirtualFilename);
				OutSummary.ModuleToDomain.Add(ModName, Entry.Domain);
				if (Entry.Domain == TEXT("Language")) ++OutSummary.AdmittedLanguage;
				else if (Entry.Domain == TEXT("Generated")) ++OutSummary.AdmittedGenerated;
				else if (Entry.Domain == TEXT("Containers")) ++OutSummary.AdmittedContainers;
				else if (Entry.Domain == TEXT("Unreal")) ++OutSummary.AdmittedUnreal;
			}
			return true;
		}

		// 2. Auto-discover Language / Generated / Containers / Unreal candidates (explicit refresh or Full profile)
		TArray<AngelscriptJITTestCatalog::FAutoCorpusEntry> Candidates;
		TArray<AngelscriptJITTestCatalog::FSkippedCorpusEntry> Skipped;
		AngelscriptJITTestCatalog::DiscoverAutoCorpusCandidates(OutSummary.Profile, Candidates, Skipped);
		OutSummary.SkippedStatic = Skipped.Num();

		// 3. Fast batched in-memory diagnostic-driven admission with local quarantine cache (0ms on subsequent runs unless ANGELSCRIPT_JIT_REPROBE=1)
		const FString CacheDir = AngelscriptJITTestCatalog::ResolveAdmissionCacheDir();
		const FString CachePath = CacheDir / FString::Printf(TEXT("AdmittedCorpusCache_%s_%d.txt"),
			AngelscriptJITTestCatalog::CorpusProfileToString(OutSummary.Profile), Candidates.Num());
		const bool bForceReprobe = FPlatformMisc::GetEnvironmentVariable(TEXT("ANGELSCRIPT_JIT_REPROBE")) == TEXT("1");
		bool bLoadedCache = false;
		if (!bForceReprobe && FPaths::FileExists(CachePath))
		{
			TArray<FString> Lines;
			if (FFileHelper::LoadFileToStringArray(Lines, *CachePath))
			{
				for (const FString& L : Lines)
				{
					const FString Trimmed = L.TrimStartAndEnd();
					if (!Trimmed.IsEmpty())
					{
						OutQuarantinedFiles.Add(Trimmed);
					}
				}
				bLoadedCache = true;
			}
		}

		if (!bLoadedCache)
		{
			int32 ProbeSeq = 0;
			const int32 BatchSize = 400;
			for (int32 Offset = 0; Offset < Candidates.Num(); Offset += BatchSize)
			{
				const int32 Count = FMath::Min(BatchSize, Candidates.Num() - Offset);
				TMap<FString, int32> BatchFileToCandidateIdx;
				for (int32 i = 0; i < Count; ++i)
				{
					BatchFileToCandidateIdx.Add(Candidates[Offset + i].VirtualFilename, Offset + i);
				}
				bool bBatchClean = false;
				for (int32 Pass = 0; Pass < 60 && !BatchFileToCandidateIdx.IsEmpty(); ++Pass)
				{
					FAngelscriptStaticJITGenerationProfile GenProfile;
					if (!FAngelscriptStaticJITGenerationProfile::TryCreate(
						FAngelscriptStaticJITBackendId::Bytecode(),
						EAngelscriptJITTargetProfile::GameDevelopment,
						GenProfile,
						&OutError))
					{
						return false;
					}
					FAngelscriptEngineConfig EngineConfig;
					GenProfile.ApplyToEngineConfig(EngineConfig);
					TUniquePtr<FAngelscriptEngine> ProbeEngine =
						MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
					FAngelscriptEngineStartupRequest Req{ true, true };
					Req.InMemorySources.Reserve(BatchFileToCandidateIdx.Num());
					for (const TPair<FString, int32>& Pair : BatchFileToCandidateIdx)
					{
						FAngelscriptInMemorySource Mem;
						Mem.VirtualPath = Candidates[Pair.Value].VirtualFilename;
						Mem.SourceBytes = Candidates[Pair.Value].SourceBytes;
						Req.InMemorySources.Add(MoveTemp(Mem));
					}
					Req.ScriptPackageName = FString::Printf(TEXT("/Script/AngelscriptJITBatch_%d"), ++ProbeSeq);
					ProbeEngine->Start(Req);
					const bool bOk = ProbeEngine->IsReady();
					const FString Diag = ProbeEngine->GetDiagnostic();
					ProbeEngine->Shutdown();
					if (bOk)
					{
						bBatchClean = true;
						break;
					}
					TSet<FString> NewlyBad;
					ExtractFailingAutoFilenames(Diag, NewlyBad);
					int32 Removed = 0;
					for (const FString& BadFile : NewlyBad)
					{
						if (BatchFileToCandidateIdx.Remove(BadFile) > 0)
						{
							OutQuarantinedFiles.Add(BadFile);
							++Removed;
						}
					}
					if (Removed == 0)
					{
						UE_LOG(LogTemp, Warning, TEXT("[JITBatchProbe] Offset=%d Pass=%d Removed=0 Remaining=%d Diag=%s"),
							Offset, Pass, BatchFileToCandidateIdx.Num(), *Diag.Left(400));
						break;
					}
				}
				if (!bBatchClean)
				{
					UE_LOG(LogTemp, Warning, TEXT("[JITBatchProbe] Batch Offset=%d did not converge; quarantining remaining %d files"),
						Offset, BatchFileToCandidateIdx.Num());
					for (const TPair<FString, int32>& Pair : BatchFileToCandidateIdx)
					{
						OutQuarantinedFiles.Add(Pair.Key);
					}
				}
			}

			// Final combined in-memory verification pass (catches cross-batch Unreal type name conflicts in 1-3 passes)
			for (int32 Pass = 0; Pass < 8; ++Pass)
			{
				FAngelscriptStaticJITGenerationProfile GenProfile;
				if (!FAngelscriptStaticJITGenerationProfile::TryCreate(
					FAngelscriptStaticJITBackendId::Bytecode(),
					EAngelscriptJITTargetProfile::GameDevelopment,
					GenProfile,
					&OutError))
				{
					return false;
				}
				FAngelscriptEngineConfig EngineConfig;
				GenProfile.ApplyToEngineConfig(EngineConfig);
				TUniquePtr<FAngelscriptEngine> ProbeEngine =
					MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
				FAngelscriptEngineStartupRequest Req{ true, true };
				Req.InMemorySources = CuratedSources;
				for (const AngelscriptJITTestCatalog::FAutoCorpusEntry& Entry : Candidates)
				{
					if (!OutQuarantinedFiles.Contains(Entry.VirtualFilename))
					{
						FAngelscriptInMemorySource Mem;
						Mem.VirtualPath = Entry.VirtualFilename;
						Mem.SourceBytes = Entry.SourceBytes;
						Req.InMemorySources.Add(MoveTemp(Mem));
					}
				}
				Req.ScriptPackageName = FString::Printf(TEXT("/Script/AngelscriptJITAdmit_%d"), Pass);
				ProbeEngine->Start(Req);
				const bool bOk = ProbeEngine->IsReady();
				const FString Diag = ProbeEngine->GetDiagnostic();
				ProbeEngine->Shutdown();
				if (bOk)
				{
					break;
				}
				TSet<FString> NewlyBad;
				ExtractFailingAutoFilenames(Diag, NewlyBad);
				int32 RemovedThisPass = 0;
				for (const FString& BadFile : NewlyBad)
				{
					if (!OutQuarantinedFiles.Contains(BadFile))
					{
						OutQuarantinedFiles.Add(BadFile);
						++RemovedThisPass;
					}
				}
				if (RemovedThisPass == 0)
				{
					OutError = FString::Printf(TEXT("Combined admission failed without identifiable JITAuto_*.as: %s"), *Diag);
					return false;
				}
			}

			// Save quarantine list cache for instant subsequent runs
			IFileManager::Get().MakeDirectory(*CacheDir, true);
			TArray<FString> SortedQuarantined = OutQuarantinedFiles.Array();
			SortedQuarantined.Sort();
			FFileHelper::SaveStringArrayToFile(SortedQuarantined, *CachePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		}

		OutSummary.SkippedCompileProbe = OutQuarantinedFiles.Num();

		// 4. Assemble final admitted in-memory sources & metadata
		TArray<AngelscriptJITTestCatalog::FAutoCorpusEntry> AdmittedEntriesForPin;
		OutSources = MoveTemp(CuratedSources);
		OutSources.Reserve(OutSources.Num() + Candidates.Num());
		for (AngelscriptJITTestCatalog::FAutoCorpusEntry& Entry : Candidates)
		{
			if (OutQuarantinedFiles.Contains(Entry.VirtualFilename))
			{
				continue;
			}
			if (OutSummary.Profile == AngelscriptJITTestCatalog::EJITCorpusProfile::Default
				&& (bRefreshPinned || !FPaths::FileExists(PinnedPath)))
			{
				AngelscriptJITTestCatalog::FAutoCorpusEntry PinCopy;
				PinCopy.Domain = Entry.Domain;
				PinCopy.FileTag = Entry.FileTag;
				PinCopy.VersionTag = Entry.VersionTag;
				AdmittedEntriesForPin.Add(MoveTemp(PinCopy));
			}
			FAngelscriptInMemorySource Mem;
			Mem.VirtualPath = Entry.VirtualFilename;
			Mem.SourceBytes = MoveTemp(Entry.SourceBytes);
			OutSources.Add(MoveTemp(Mem));

			OutCaseIds.Add(Entry.CaseId);
			const FString ModName = FPaths::GetBaseFilename(Entry.VirtualFilename);
			OutSummary.ModuleToDomain.Add(ModName, Entry.Domain);
			if (Entry.Domain == TEXT("Language"))
			{
				++OutSummary.AdmittedLanguage;
			}
			else if (Entry.Domain == TEXT("Generated"))
			{
				++OutSummary.AdmittedGenerated;
			}
			else if (Entry.Domain == TEXT("Containers"))
			{
				++OutSummary.AdmittedContainers;
			}
			else if (Entry.Domain == TEXT("Unreal"))
			{
				++OutSummary.AdmittedUnreal;
			}
		}
		if (!AdmittedEntriesForPin.IsEmpty())
		{
			FString SaveErr;
			if (!AngelscriptJITTestCatalog::SavePinnedCorpusEntries(PinnedPath, AdmittedEntriesForPin, SaveErr))
			{
				UE_LOG(LogTemp, Warning, TEXT("[StaticJITGenTests] %s"), *SaveErr);
			}
		}
		return true;
	}

	struct FCompiledSuiteOwner
	{
		TUniquePtr<FAngelscriptEngine> Engine;
		TArray<asIScriptModule*> Modules;
		TArray<FString> CaseIds;

		~FCompiledSuiteOwner()
		{
			if (Engine.IsValid())
			{
				Engine->Shutdown();
				Engine.Reset();
			}
		}

		bool CompileFromInMemorySources(
			const TArray<FAngelscriptInMemorySource>& InSources,
			const TArray<FString>& InCaseIds,
			const TCHAR* PackageName,
			FString& OutError,
			FAngelscriptStaticJITBackendId BackendId = FAngelscriptStaticJITBackendId::Bytecode())
		{
			CaseIds = InCaseIds;

			FAngelscriptStaticJITGenerationProfile GenProfile;
			if (!FAngelscriptStaticJITGenerationProfile::TryCreate(
				BackendId,
				EAngelscriptJITTargetProfile::GameDevelopment,
				GenProfile,
				&OutError))
			{
				return false;
			}
			FAngelscriptEngineConfig EngineConfig;
			GenProfile.ApplyToEngineConfig(EngineConfig);
			Engine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
			FAngelscriptEngineStartupRequest StartupReq{ true, true };
			StartupReq.InMemorySources = InSources;
			StartupReq.ScriptPackageName = PackageName;
			Engine->Start(StartupReq);
			if (!Engine->IsReady())
			{
				OutError = Engine->GetDiagnostic();
				return false;
			}
			asIScriptEngine* RawEngine = Engine->GetScriptEngine();
			if (RawEngine == nullptr)
			{
				OutError = TEXT("GetScriptEngine returned null.");
				return false;
			}
			const asUINT Count = RawEngine->GetModuleCount();
			for (asUINT Idx = 0; Idx < Count; ++Idx)
			{
				if (asIScriptModule* Mod = RawEngine->GetModuleByIndex(Idx))
				{
					Modules.Add(Mod);
				}
			}
			return !Modules.IsEmpty();
		}

		bool CompileCuratedOnlySuite(
			const TCHAR* PackageName,
			FString& OutError,
			FAngelscriptStaticJITBackendId BackendId = FAngelscriptStaticJITBackendId::Bytecode())
		{
			TArray<FAngelscriptInMemorySource> Sources;
			TArray<FString> Ids;
			if (!AngelscriptJITTestCatalog::BuildCuratedInMemorySources(Sources, Ids, OutError))
			{
				return false;
			}
			return CompileFromInMemorySources(Sources, Ids, PackageName, OutError, BackendId);
		}
	};

	static FAngelscriptJITLibraryGenerationSettings MakeProviderSettings(
		const TCHAR* ProviderName,
		const TCHAR* CppNamespace,
		const TCHAR* SeedTag)
	{
		FAngelscriptJITLibraryGenerationSettings Settings;
		Settings.TargetProfile = EAngelscriptJITTargetProfile::GameDevelopment;
		Settings.ProviderName = ProviderName;
		Settings.OwnerModuleName = TEXT("AngelscriptJITRunTests");
		Settings.CppNamespace = CppNamespace;
		Settings.bEmitDebugMetadata = true;

		const TArray<FString> IdInputs = { FString(ProviderName), FString(CppNamespace), FString(SeedTag) };
		Settings.ProviderId.Hash = FAngelscriptJITTargetProfiles::BuildNativeEnvironmentFingerprint(
			Settings.TargetProfile, IdInputs);
		Settings.ArtifactProfile.Hash = FAngelscriptJITTargetProfiles::BuildNativeEnvironmentFingerprint(
			Settings.TargetProfile, { TEXT("AngelscriptJITRunTests"), FString(CppNamespace) });
		Settings.NativeEnvironmentFingerprint =
			FAngelscriptJITTargetProfiles::BuildCurrentNativeEnvironmentFingerprint(Settings.TargetProfile);

		Settings.KnownNativeCallModules.Add(FName(TEXT("Core")));
		Settings.KnownNativeCallModules.Add(FName(TEXT("CoreUObject")));
		Settings.KnownNativeCallModules.Add(FName(TEXT("Engine")));
		Settings.KnownNativeCallModules.Add(FName(TEXT("AngelscriptCore")));
		Settings.KnownNativeCallModules.Add(FName(TEXT("AngelscriptRuntime")));
		Settings.KnownNativeCallModules.Add(FName(TEXT("AngelscriptTestCode")));
		Settings.PublicNativeCallDependencyModules = Settings.KnownNativeCallModules;
		return Settings;
	}

	static bool GenerateForBackend(
		const FCompiledSuiteOwner& Suite,
		const FAngelscriptStaticJITBackendId& BackendId,
		const FAngelscriptJITLibraryGenerationSettings& Settings,
		FAngelscriptStaticJITGeneratorOutput& OutOutput,
		FString& OutError)
	{
		if (!RegisterAngelscriptBytecodeJITBackend(&OutError))
		{
			return false;
		}
		if (BackendId == FAngelscriptStaticJITBackendId::TypedAST()
			&& !RegisterAngelscriptTypedASTJITBackend(&OutError))
		{
			return false;
		}

		FAngelscriptStaticJITProviderGenerationRequest Req;
		Req.BackendId = BackendId;
		Req.Settings = Settings;
		Req.GenerationSnapshot = Suite.Engine->GetStaticJITGenerationSnapshot();
		if (Req.GenerationSnapshot.IsValid())
		{
			Req.Settings.ArtifactProfile = Req.GenerationSnapshot->ArtifactProfile;
		}
		if (BackendId == FAngelscriptStaticJITBackendId::TypedAST())
		{
			BuildAngelscriptTypedASTJITGenerationCapabilityProfile(
				EAngelscriptTypedASTJITDirectCapability::None,
				Req.TypedASTJITCapabilityProfile,
				&OutError);
			BuildAngelscriptTypedASTJITExecutionRequirementsSnapshot(
				EAngelscriptTypedASTJITDirectCapability::None,
				Req.TypedASTJITExecutionRequirements,
				&OutError);
			Req.CaptureProfile = Req.GenerationSnapshot.IsValid()
				? Req.GenerationSnapshot->CaptureProfile
				: EAngelscriptStaticJITCaptureProfile::VerifiedCanonicalAST;
		}
		else
		{
			Req.CaptureProfile = Req.GenerationSnapshot.IsValid()
				? Req.GenerationSnapshot->CaptureProfile
				: EAngelscriptStaticJITCaptureProfile::Bytecode;
		}
		Req.CompiledSourceGraph = MakeArrayView(Suite.Modules);
		Req.EmitModuleSet = MakeArrayView(Suite.Modules);
		return GenerateStaticJITProviderArtifacts(Req, OutOutput, &OutError);
	}

	static void ShardProviderModuleSources(
		FAngelscriptJITGenerationOutput& ProviderOutput,
		const TCHAR* NamespacePrefix,
		int32 NumShards = 16)
	{
		TArray<FAngelscriptJITGeneratedFile> NonModuleFiles;
		TArray<FAngelscriptJITGeneratedFile> ModuleFiles;
		for (FAngelscriptJITGeneratedFile& File : ProviderOutput.Files)
		{
			if (File.Kind == EAngelscriptJITGeneratedFileKind::ModuleSource)
			{
				ModuleFiles.Add(MoveTemp(File));
			}
			else
			{
				NonModuleFiles.Add(MoveTemp(File));
			}
		}
		if (ModuleFiles.Num() <= NumShards)
		{
			// Restore original order if already small
			ProviderOutput.Files = MoveTemp(NonModuleFiles);
			ProviderOutput.Files.Append(MoveTemp(ModuleFiles));
			return;
		}

		// Sort module files deterministically by RelativePath so shard assignment is 100% reproducible
		ModuleFiles.Sort([](const FAngelscriptJITGeneratedFile& A, const FAngelscriptJITGeneratedFile& B)
		{
			return A.RelativePath < B.RelativePath;
		});

		TArray<FString> ShardContents;
		ShardContents.SetNum(NumShards);
		for (int32 s = 0; s < NumShards; ++s)
		{
			ShardContents[s] = TEXT("// @angelscript-jit-owned revision=2 kind=module-source\n");
			ShardContents[s].Reserve(64 * 1024);
		}

		for (int32 i = 0; i < ModuleFiles.Num(); ++i)
		{
			// Stable module-to-shard mapping: adding/removing one module dirties only its owning shard.
			const int32 ShardIdx = static_cast<int32>(
				FCrc::StrCrc32(*ModuleFiles[i].RelativePath) % static_cast<uint32>(NumShards));
			ShardContents[ShardIdx] += TEXT("\n// === Sharded Module: ");
			ShardContents[ShardIdx] += ModuleFiles[i].RelativePath;
			ShardContents[ShardIdx] += TEXT(" ===\n");
			ShardContents[ShardIdx] += ModuleFiles[i].Content;
			ShardContents[ShardIdx] += TEXT("\n");
		}

		ProviderOutput.Files = MoveTemp(NonModuleFiles);
		for (int32 s = 0; s < NumShards; ++s)
		{
			FAngelscriptJITGeneratedFile ShardFile;
			ShardFile.Kind = EAngelscriptJITGeneratedFileKind::ModuleSource;
			ShardFile.RelativePath = FString::Printf(TEXT("%s.Shard_%02d.GameDevelopment.jit.cpp"), NamespacePrefix, s);
			ShardFile.Content = MoveTemp(ShardContents[s]);
			ProviderOutput.Files.Add(MoveTemp(ShardFile));
		}

		// Keep OwnedFiles and OwnedFiles.generated.json synchronized with the sharded RelativePaths
		TArray<FString> SortedRelPaths;
		SortedRelPaths.Reserve(ProviderOutput.Files.Num());
		for (const FAngelscriptJITGeneratedFile& F : ProviderOutput.Files)
		{
			SortedRelPaths.Add(F.RelativePath);
		}
		SortedRelPaths.Sort();
		ProviderOutput.OwnedFiles = SortedRelPaths;
		for (FAngelscriptJITGeneratedFile& F : ProviderOutput.Files)
		{
			if (F.RelativePath == TEXT("OwnedFiles.generated.json"))
			{
				const int32 FilesPos = F.Content.Find(TEXT("\"files\": ["));
				if (FilesPos != INDEX_NONE)
				{
					FString NewContent = F.Content.Left(FilesPos);
					NewContent += TEXT("\"files\": [\n");
					for (int32 i = 0; i < SortedRelPaths.Num(); ++i)
					{
						NewContent += TEXT("    \"");
						NewContent += SortedRelPaths[i];
						NewContent += (i + 1 < SortedRelPaths.Num()) ? TEXT("\",\n") : TEXT("\"\n");
					}
					NewContent += TEXT("  ]\n}");
					F.Content = MoveTemp(NewContent);
				}
				break;
			}
		}
	}

	static int32 CountTypedASTHits(const FAngelscriptStaticJITGeneratorOutput& Output)
	{
		int32 Hits = 0;
		for (const FAngelscriptStaticJITFunctionResult& Fn : Output.Functions)
		{
			if (Fn.Disposition == EAngelscriptStaticJITFunctionDisposition::Emitted
				&& Fn.ActualBackendId == FAngelscriptStaticJITBackendId::TypedAST())
			{
				++Hits;
			}
		}
		return Hits;
	}

	static const TCHAR* ClassifyScalarTypeId(int TypeId, asDWORD Flags)
	{
		if ((Flags & asTM_INOUTREF) != 0)
		{
			return nullptr;
		}
		switch (TypeId)
		{
		case asTYPEID_VOID:   return TEXT("void");
		case asTYPEID_BOOL:   return TEXT("bool");
		case asTYPEID_INT8:
		case asTYPEID_INT16:
		case asTYPEID_INT32:  return TEXT("int32");
		case asTYPEID_UINT8:
		case asTYPEID_UINT16:
		case asTYPEID_UINT32: return TEXT("uint32");
		case asTYPEID_INT64:  return TEXT("int64");
		case asTYPEID_UINT64: return TEXT("uint64");
		case asTYPEID_FLOAT:  return TEXT("float32");
		case asTYPEID_DOUBLE: return TEXT("float64");
		default:              return nullptr;
		}
	}
}

TEST_CASE("AngelscriptJITGen.StaticJIT.GenerateDualBackendsAndWriteHandoffManifest", "[JITGen][StaticJIT]")
{
	TArray<FAngelscriptInMemorySource> SuiteSources;
	TSet<FString> QuarantinedAutoFiles;
	TArray<FString> AdmittedCaseIds;
	StaticJITGenTestsPrivate::FCorpusAdmissionSummary Admission;
	FString AdmissionError;
	const bool bAdmitted = StaticJITGenTestsPrivate::BuildFullCorpusInMemoryWithAdmission(
		SuiteSources, QuarantinedAutoFiles, AdmittedCaseIds, Admission, AdmissionError);
	INFO(TCHAR_TO_UTF8(*AdmissionError));
	REQUIRE(bAdmitted);

	StaticJITGenTestsPrivate::FCompiledSuiteOwner Suite;
	FString CompileError;
	const bool bCompiled = Suite.CompileFromInMemorySources(
		SuiteSources, AdmittedCaseIds, TEXT("/Script/AngelscriptJITTestSuite"), CompileError);
	INFO(TCHAR_TO_UTF8(*CompileError));
	REQUIRE(bCompiled);
	const bool bPerfOnlyMode = FPlatformMisc::GetEnvironmentVariable(TEXT("ANGELSCRIPT_JIT_PERF_ONLY")) == TEXT("1");
	REQUIRE(Suite.Modules.Num() >= (bPerfOnlyMode ? 5 : 17));

	int32 TotalScriptFunctions = 0;
	for (asIScriptModule* Mod : Suite.Modules)
	{
		TotalScriptFunctions += static_cast<int32>(Mod->GetFunctionCount());
	}
	REQUIRE(TotalScriptFunctions > 0);

	// 1. Generate BytecodeJIT provider in namespace ASJIT_Bytecode
	const FAngelscriptJITLibraryGenerationSettings BcSettings =
		StaticJITGenTestsPrivate::MakeProviderSettings(
			AngelscriptJITTestCatalog::GetBytecodeProviderName(),
			AngelscriptJITTestCatalog::GetBytecodeNamespace(),
			TEXT("Bytecode"));
	FAngelscriptStaticJITGeneratorOutput BcOutput;
	FString BcError;
	const bool bBcOk = StaticJITGenTestsPrivate::GenerateForBackend(
		Suite, FAngelscriptStaticJITBackendId::Bytecode(), BcSettings, BcOutput, BcError);
	INFO(TCHAR_TO_UTF8(*BcError));
	REQUIRE(bBcOk);
	REQUIRE(BcOutput.bHasProviderOutput);
	int32 BcFallbackToVMCount = 0;
	int32 BcFallbackWithDetailCount = 0;
	for (const FAngelscriptStaticJITFunctionResult& Rec : BcOutput.Functions)
	{
		if (Rec.Disposition == EAngelscriptStaticJITFunctionDisposition::Unsupported)
		{
			++BcFallbackToVMCount;
			if (!Rec.Detail.IsEmpty())
			{
				++BcFallbackWithDetailCount;
			}
		}
	}
	if (!bPerfOnlyMode)
	{
		CHECK(BcFallbackToVMCount >= 1);
		CHECK(BcFallbackWithDetailCount >= 1);
	}
	CHECK(BcOutput.ProviderOutput.Functions.Num() + BcFallbackToVMCount >= TotalScriptFunctions);

	// 2. Generate TypedASTJIT provider in namespace ASJIT_TypedAST
	FString TypedASTProbeError;
	const bool bTypedASTAvailable = RegisterAngelscriptTypedASTJITBackend(&TypedASTProbeError);
	FAngelscriptStaticJITGeneratorOutput AstOutput;
	if (bTypedASTAvailable)
	{
		StaticJITGenTestsPrivate::FCompiledSuiteOwner AstSuite;
		FString AstCompileError;
		const bool bAstCompiled = AstSuite.CompileFromInMemorySources(
			SuiteSources,
			AdmittedCaseIds,
			TEXT("/Script/AngelscriptJITGenTypedASTSuite"),
			AstCompileError,
			FAngelscriptStaticJITBackendId::TypedAST());
		INFO(TCHAR_TO_UTF8(*AstCompileError));
		REQUIRE(bAstCompiled);

		const FAngelscriptJITLibraryGenerationSettings AstSettings =
			StaticJITGenTestsPrivate::MakeProviderSettings(
				AngelscriptJITTestCatalog::GetTypedASTProviderName(),
				AngelscriptJITTestCatalog::GetTypedASTNamespace(),
				TEXT("TypedAST"));
		FString AstError;
		const bool bAstOk = StaticJITGenTestsPrivate::GenerateForBackend(
			AstSuite, FAngelscriptStaticJITBackendId::TypedAST(), AstSettings, AstOutput, AstError);
		INFO(TCHAR_TO_UTF8(*AstError));
		REQUIRE(bAstOk);
		REQUIRE(AstOutput.bHasProviderOutput);
		CHECK(AstOutput.ProviderOutput.Functions.Num() == BcOutput.ProviderOutput.Functions.Num());
	}

	// 3. Shard ModuleSource files into 16 deterministic translation units before publish
	StaticJITGenTestsPrivate::ShardProviderModuleSources(
		BcOutput.ProviderOutput, AngelscriptJITTestCatalog::GetBytecodeNamespace(), 16);
	if (bTypedASTAvailable)
	{
		StaticJITGenTestsPrivate::ShardProviderModuleSources(
			AstOutput.ProviderOutput, AngelscriptJITTestCatalog::GetTypedASTNamespace(), 16);
	}

	// 4. Verify namespace isolation & macro cleanup in generated C++ files
	auto VerifyNamespaceIsolation = [](const FAngelscriptJITGenerationOutput& Out, const TCHAR* ExpectedNs)
	{
		const FString OpenNs = FString::Printf(TEXT("namespace %s"), ExpectedNs);
		bool bCheckedHeader = false;
		bool bCheckedProvider = false;
		int32 ModuleSourceCount = 0;
		for (const FAngelscriptJITGeneratedFile& File : Out.Files)
		{
			if (File.Kind == EAngelscriptJITGeneratedFileKind::ProviderHeader)
			{
				bCheckedHeader = true;
				CHECK(File.Content.Contains(OpenNs));
				CHECK(File.Content.Contains(TEXT("GetGeneratedAngelscriptJITLibraryView()")));
			}
			else if (File.Kind == EAngelscriptJITGeneratedFileKind::ProviderSource)
			{
				bCheckedProvider = true;
				CHECK(File.Content.Contains(OpenNs));
			}
			else if (File.Kind == EAngelscriptJITGeneratedFileKind::ModuleSource)
			{
				++ModuleSourceCount;
				CHECK(File.Content.Contains(OpenNs));
				CHECK(File.Content.Contains(TEXT("#undef SCRIPT_DEBUG_FILENAME")));
			}
		}
		CHECK(bCheckedHeader);
		CHECK(bCheckedProvider);
		CHECK(ModuleSourceCount >= 6);
	};
	VerifyNamespaceIsolation(BcOutput.ProviderOutput, AngelscriptJITTestCatalog::GetBytecodeNamespace());
	if (bTypedASTAvailable)
	{
		VerifyNamespaceIsolation(AstOutput.ProviderOutput, AngelscriptJITTestCatalog::GetTypedASTNamespace());
	}

	// 5. Publish providers incrementally to AngelscriptJITRunTests/Generated/{Bytecode,TypedAST}/
	const FString BcDir = AngelscriptJITTestCatalog::ResolveBytecodeGeneratedDir();
	const FString AstDir = AngelscriptJITTestCatalog::ResolveTypedASTGeneratedDir();
	IFileManager::Get().MakeDirectory(*BcDir, true);

	const FAngelscriptJITGeneratedFilePublication BcPub1 =
		FAngelscriptJITGeneratedFileStore::Publish(BcDir, BcOutput.ProviderOutput);
	INFO(TCHAR_TO_UTF8(*BcPub1.Error));
	REQUIRE(BcPub1.bSuccess);

	FAngelscriptJITGeneratedFilePublication AstPub1;
	bool bRemovedStaleTypedAST = false;
	if (bTypedASTAvailable)
	{
		IFileManager::Get().MakeDirectory(*AstDir, true);
		AstPub1 = FAngelscriptJITGeneratedFileStore::Publish(AstDir, AstOutput.ProviderOutput);
		INFO(TCHAR_TO_UTF8(*AstPub1.Error));
		REQUIRE(AstPub1.bSuccess);
	}
	else if (IFileManager::Get().DirectoryExists(*AstDir))
	{
		TArray<FString> StaleFiles;
		IFileManager::Get().FindFilesRecursive(StaleFiles, *AstDir, TEXT("*"), true, false);
		for (const FString& Stale : StaleFiles)
		{
			if (IFileManager::Get().Delete(*Stale, false, true, true))
			{
				bRemovedStaleTypedAST = true;
			}
		}
	}

	// 6. Verify idempotent second publish (0 files written, 100% unchanged -> zero UBT churn!)
	const FAngelscriptJITGeneratedFilePublication BcPub2 =
		FAngelscriptJITGeneratedFileStore::Publish(BcDir, BcOutput.ProviderOutput);
	REQUIRE(BcPub2.bSuccess);
	CHECK(BcPub2.WrittenFiles.IsEmpty());
	CHECK(BcPub2.RemovedFiles.IsEmpty());
	CHECK(BcPub2.UnchangedFiles.Num() == BcOutput.ProviderOutput.Files.Num());

	if (bTypedASTAvailable)
	{
		const FAngelscriptJITGeneratedFilePublication AstPub2 =
			FAngelscriptJITGeneratedFileStore::Publish(AstDir, AstOutput.ProviderOutput);
		REQUIRE(AstPub2.bSuccess);
		CHECK(AstPub2.WrittenFiles.IsEmpty());
		CHECK(AstPub2.RemovedFiles.IsEmpty());
		CHECK(AstPub2.UnchangedFiles.Num() == AstOutput.ProviderOutput.Files.Num());
	}

	// 7. Build auto-drivable function list for AngelscriptJITRunTests
	TMap<FString, FString> ModuleKeyToName;
	for (const FAngelscriptJITGeneratedModule& ModInfo : BcOutput.ProviderOutput.Modules)
	{
		ModuleKeyToName.Add(ModInfo.ModuleKey.Hash.ToHexString(), ModInfo.CanonicalModuleName);
	}
	TSet<FString> EmittedFnKeys;
	for (const FAngelscriptJITGeneratedFunction& Fn : BcOutput.ProviderOutput.Functions)
	{
		if (const FString* ModName = ModuleKeyToName.Find(Fn.ModuleKey.Hash.ToHexString()))
		{
			EmittedFnKeys.Add(FString::Printf(TEXT("%s::%s"), **ModName, *Fn.CanonicalDeclaration));
		}
	}

	TArray<TSharedPtr<FJsonValue>> AutoDiffFunctions;
	for (asIScriptModule* Mod : Suite.Modules)
	{
		if (Mod == nullptr) continue;
		const FString ModName = UTF8_TO_TCHAR(Mod->GetName());
		if (!ModName.StartsWith(TEXT("JITAuto_")) && !ModName.StartsWith(TEXT("JITPinned_")))
		{
			continue;
		}
		const FString* DomainPtr = Admission.ModuleToDomain.Find(ModName);
		const FString Domain = DomainPtr != nullptr ? *DomainPtr : TEXT("Auto");

		for (asUINT i = 0; i < Mod->GetFunctionCount(); ++i)
		{
			asIScriptFunction* Fn = Mod->GetFunctionByIndex(i);
			if (Fn == nullptr) continue;
			const FString FnName = UTF8_TO_TCHAR(Fn->GetName());
			if (FnName.StartsWith(TEXT("_")) || FnName.Contains(TEXT("$")))
			{
				continue;
			}
			const asUINT ParamCount = Fn->GetParamCount();
			if (ParamCount > 3)
			{
				continue;
			}
			asDWORD RetFlags = 0;
			const int RetTypeId = Fn->GetReturnTypeId(&RetFlags);
			const TCHAR* RetKind = StaticJITGenTestsPrivate::ClassifyScalarTypeId(RetTypeId, RetFlags);
			if (RetKind == nullptr)
			{
				continue;
			}

			TArray<TSharedPtr<FJsonValue>> ParamKindsJson;
			bool bAllParamsScalar = true;
			for (asUINT p = 0; p < ParamCount; ++p)
			{
				int PTypeId = 0;
				asDWORD PFlags = 0;
				Fn->GetParam(p, &PTypeId, &PFlags);
				const TCHAR* PKind = StaticJITGenTestsPrivate::ClassifyScalarTypeId(PTypeId, PFlags);
				if (PKind == nullptr || FCString::Strcmp(PKind, TEXT("void")) == 0)
				{
					bAllParamsScalar = false;
					break;
				}
				ParamKindsJson.Add(MakeShared<FJsonValueString>(PKind));
			}
			if (!bAllParamsScalar)
			{
				continue;
			}

			const FString Decl = UTF8_TO_TCHAR(Fn->GetDeclaration(false, false, false));
			const bool bEmitted = EmittedFnKeys.Contains(FString::Printf(TEXT("%s::%s"), *ModName, *Decl));

			TSharedRef<FJsonObject> FnObj = MakeShared<FJsonObject>();
			FnObj->SetStringField(TEXT("module"), ModName);
			FnObj->SetStringField(TEXT("function"), FnName);
			FnObj->SetStringField(TEXT("domain"), Domain);
			FnObj->SetStringField(TEXT("returnKind"), RetKind);
			FnObj->SetArrayField(TEXT("paramKinds"), ParamKindsJson);
			FnObj->SetBoolField(TEXT("bFallbackToVM"), !bEmitted);
			AutoDiffFunctions.Add(MakeShared<FJsonValueObject>(FnObj));
		}
	}

	// 8. Write handoff manifest JITTestHandoffManifest.json for RunJITTests.ps1 & AngelscriptJITRunTests
	const bool bAnyFileChanged = !BcPub1.WrittenFiles.IsEmpty()
		|| !BcPub1.RemovedFiles.IsEmpty()
		|| !AstPub1.WrittenFiles.IsEmpty()
		|| !AstPub1.RemovedFiles.IsEmpty()
		|| bRemovedStaleTypedAST;

	const int32 TypedASTHits = bTypedASTAvailable ? StaticJITGenTestsPrivate::CountTypedASTHits(AstOutput) : 0;
	if (bTypedASTAvailable)
	{
		const double HitPct = AstOutput.ProviderOutput.Functions.Num() > 0
			? (100.0 * static_cast<double>(TypedASTHits) / static_cast<double>(AstOutput.ProviderOutput.Functions.Num()))
			: 0.0;
		INFO("CorpusProfile=" << TCHAR_TO_UTF8(AngelscriptJITTestCatalog::CorpusProfileToString(Admission.Profile))
			<< " Modules=" << Suite.Modules.Num()
			<< " AutoDiffFunctions=" << AutoDiffFunctions.Num()
			<< " TypedASTHits=" << TypedASTHits << "/" << AstOutput.ProviderOutput.Functions.Num()
			<< " (" << HitPct << "%)");
		CHECK(TypedASTHits >= (bPerfOnlyMode ? 10 : 60));
	}

	TSharedRef<FJsonObject> Manifest = MakeShared<FJsonObject>();
	Manifest->SetBoolField(TEXT("bAnyFileChanged"), bAnyFileChanged);
	Manifest->SetBoolField(TEXT("typedASTAvailable"), bTypedASTAvailable);
	if (!bTypedASTAvailable)
	{
		Manifest->SetStringField(TEXT("typedASTUnavailableReason"), TypedASTProbeError);
	}
	Manifest->SetBoolField(TEXT("usePinnedCorpus"), Admission.bUsedPinnedCorpus);
	Manifest->SetStringField(TEXT("corpusProfile"), AngelscriptJITTestCatalog::CorpusProfileToString(Admission.Profile));
	Manifest->SetNumberField(TEXT("curatedCaseCount"), Admission.CuratedCount);
	Manifest->SetNumberField(TEXT("admittedLanguageCases"), Admission.AdmittedLanguage);
	Manifest->SetNumberField(TEXT("admittedGeneratedCases"), Admission.AdmittedGenerated);
	Manifest->SetNumberField(TEXT("admittedContainersCases"), Admission.AdmittedContainers);
	Manifest->SetNumberField(TEXT("admittedUnrealCases"), Admission.AdmittedUnreal);
	Manifest->SetNumberField(TEXT("skippedStaticCases"), Admission.SkippedStatic);
	Manifest->SetNumberField(TEXT("skippedCompileProbeCases"), Admission.SkippedCompileProbe);
	Manifest->SetNumberField(TEXT("autoDiffFunctionCount"), AutoDiffFunctions.Num());
	Manifest->SetStringField(TEXT("bytecodeProviderId"), BcOutput.ProviderOutput.ProviderId.Hash.ToHexString());
	Manifest->SetStringField(TEXT("typedASTProviderId"),
		bTypedASTAvailable ? AstOutput.ProviderOutput.ProviderId.Hash.ToHexString() : FString());
	Manifest->SetNumberField(TEXT("bytecodeFunctionCount"), BcOutput.ProviderOutput.Functions.Num());
	Manifest->SetNumberField(TEXT("typedASTFunctionCount"),
		bTypedASTAvailable ? AstOutput.ProviderOutput.Functions.Num() : 0);
	Manifest->SetNumberField(TEXT("typedASTHitCount"), TypedASTHits);
	Manifest->SetNumberField(TEXT("bytecodeWrittenCount"), BcPub1.WrittenFiles.Num());
	Manifest->SetNumberField(TEXT("typedASTWrittenCount"), AstPub1.WrittenFiles.Num());
	Manifest->SetArrayField(TEXT("autoDiffFunctions"), AutoDiffFunctions);

	TArray<TSharedPtr<FJsonValue>> CaseArray;
	for (const FString& Id : Suite.CaseIds)
	{
		CaseArray.Add(MakeShared<FJsonValueString>(Id));
	}
	Manifest->SetArrayField(TEXT("cases"), CaseArray);

	TArray<FString> SortedQuarantined = QuarantinedAutoFiles.Array();
	SortedQuarantined.Sort();
	TArray<TSharedPtr<FJsonValue>> QuarantinedArray;
	for (const FString& Name : SortedQuarantined)
	{
		QuarantinedArray.Add(MakeShared<FJsonValueString>(Name));
	}
	Manifest->SetArrayField(TEXT("quarantinedAutoFiles"), QuarantinedArray);

	FString ManifestJson;
	const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer =
		TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&ManifestJson);
	REQUIRE(FJsonSerializer::Serialize(Manifest, Writer));

	const FString ManifestPath = AngelscriptJITTestCatalog::ResolveManifestPath();
	REQUIRE(FFileHelper::SaveStringToFile(ManifestJson, *ManifestPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));

	// 9. Write machine-readable bytecode opcode & backend coverage report JITCoverageReport.json
	{
		TMap<int32, int32> OpcodeHistogram;
		int32 TotalBytecodeInstructions = 0;
		for (asIScriptModule* Mod : Suite.Modules)
		{
			if (Mod == nullptr) continue;
			auto ScanFunc = [&](asIScriptFunction* Fn)
			{
				asUINT BcLen = 0;
				const asDWORD* Bc = Fn != nullptr ? Fn->GetByteCode(&BcLen) : nullptr;
				for (asUINT Off = 0; Bc != nullptr && Off < BcLen;)
				{
					const asEBCInstr Op = static_cast<asEBCInstr>(*reinterpret_cast<const asBYTE*>(&Bc[Off]));
					if (static_cast<int32>(Op) >= static_cast<int32>(asBC_MAXBYTECODE)) break;
					const int32 Size = asBCTypeSize[asBCInfo[Op].type];
					if (Size <= 0) break;
					OpcodeHistogram.FindOrAdd(static_cast<int32>(Op))++;
					++TotalBytecodeInstructions;
					Off += static_cast<asUINT>(Size);
				}
			};
			for (asUINT i = 0; i < Mod->GetFunctionCount(); ++i)
			{
				ScanFunc(Mod->GetFunctionByIndex(i));
			}
			for (asUINT t = 0; t < Mod->GetObjectTypeCount(); ++t)
			{
				if (asITypeInfo* TypeInfo = Mod->GetObjectTypeByIndex(t))
				{
					for (asUINT m = 0; m < TypeInfo->GetMethodCount(); ++m)
					{
						ScanFunc(TypeInfo->GetMethodByIndex(m));
					}
					for (asUINT f = 0; f < TypeInfo->GetFactoryCount(); ++f)
					{
						ScanFunc(TypeInfo->GetFactoryByIndex(f));
					}
				}
			}
		}

		TArray<TSharedPtr<FJsonValue>> CoveredOpcodes;
		TArray<TSharedPtr<FJsonValue>> UncoveredOpcodes;
		int32 ValidOpcodeCount = 0;
		for (int32 OpIdx = 0; OpIdx < static_cast<int32>(asBC_MAXBYTECODE); ++OpIdx)
		{
			const char* OpName = asBCInfo[OpIdx].name;
			if (OpName == nullptr || OpName[0] == '\0') continue;
			++ValidOpcodeCount;
			if (OpcodeHistogram.Contains(OpIdx))
			{
				CoveredOpcodes.Add(MakeShared<FJsonValueString>(UTF8_TO_TCHAR(OpName)));
			}
			else
			{
				UncoveredOpcodes.Add(MakeShared<FJsonValueString>(UTF8_TO_TCHAR(OpName)));
			}
		}

		const int32 EmittedFnCount = BcOutput.ProviderOutput.Functions.Num();
		const double OpcodeCoveragePct = ValidOpcodeCount > 0
			? (100.0 * static_cast<double>(CoveredOpcodes.Num()) / static_cast<double>(ValidOpcodeCount))
			: 0.0;
		const double TypedASTHitPct = EmittedFnCount > 0
			? (100.0 * static_cast<double>(TypedASTHits) / static_cast<double>(EmittedFnCount))
			: 0.0;

		TSharedRef<FJsonObject> CovReport = MakeShared<FJsonObject>();
		CovReport->SetStringField(TEXT("corpusProfile"), AngelscriptJITTestCatalog::CorpusProfileToString(Admission.Profile));
		CovReport->SetNumberField(TEXT("moduleCount"), Suite.Modules.Num());
		CovReport->SetNumberField(TEXT("caseCount"), Suite.CaseIds.Num());
		CovReport->SetNumberField(TEXT("admittedLanguageCases"), Admission.AdmittedLanguage);
		CovReport->SetNumberField(TEXT("admittedContainersCases"), Admission.AdmittedContainers);
		CovReport->SetNumberField(TEXT("admittedUnrealCases"), Admission.AdmittedUnreal);
		CovReport->SetNumberField(TEXT("skippedStaticCases"), Admission.SkippedStatic);
		CovReport->SetNumberField(TEXT("skippedCompileProbeCases"), Admission.SkippedCompileProbe);
		CovReport->SetNumberField(TEXT("autoDiffFunctionCount"), AutoDiffFunctions.Num());
		CovReport->SetNumberField(TEXT("totalFunctions"), EmittedFnCount);
		CovReport->SetNumberField(TEXT("bytecodeEmittedFunctions"), EmittedFnCount);
		// Count native-direct helper/fast-path sites vs ScriptCallNative bridge sites in TypedAST generated code
		auto CountSubstring = [](const FString& Haystack, const TCHAR* Needle) -> int32
		{
			int32 Count = 0;
			int32 Pos = 0;
			const int32 NeedleLen = FCString::Strlen(Needle);
			while ((Pos = Haystack.Find(Needle, ESearchCase::CaseSensitive, ESearchDir::FromStart, Pos)) != INDEX_NONE)
			{
				++Count;
				Pos += NeedleLen;
			}
			return Count;
		};
		int32 ScriptCallNativeBridgeCount = 0;
		int32 NativeDirectHelperCount = 0;
		for (const FAngelscriptJITGeneratedFile& F : AstOutput.ProviderOutput.Files)
		{
			if (F.Kind != EAngelscriptJITGeneratedFileKind::ModuleSource) continue;
			ScriptCallNativeBridgeCount += CountSubstring(F.Content, TEXT("FStaticJITFunction::ScriptCallNative("));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT("asjit_array_"));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT("asjit_checked_field<"));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT("asjit_fdiv<"));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT("FVector::"));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT(").Num())"));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT(").Len())"));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT(").Contains("));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT(").IsEmpty())"));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT(").ToUpper())"));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT(").ToLower())"));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT(").Size())"));
			NativeDirectHelperCount += CountSubstring(F.Content, TEXT(").SizeSquared())"));
		}
		const int32 TotalNativeSites = NativeDirectHelperCount + ScriptCallNativeBridgeCount;
		const double NativeDirectPct = TotalNativeSites > 0
			? (100.0 * static_cast<double>(NativeDirectHelperCount) / static_cast<double>(TotalNativeSites))
			: 0.0;

		CovReport->SetNumberField(TEXT("typedASTHitFunctions"), TypedASTHits);
		CovReport->SetNumberField(TEXT("typedASTHitPercent"), TypedASTHitPct);
		CovReport->SetNumberField(TEXT("nativeDirectCallCount"), NativeDirectHelperCount);
		CovReport->SetNumberField(TEXT("scriptCallNativeBridgeCount"), ScriptCallNativeBridgeCount);
		CovReport->SetNumberField(TEXT("nativeDirectPercent"), NativeDirectPct);
		CovReport->SetNumberField(TEXT("totalBytecodeInstructions"), TotalBytecodeInstructions);
		CovReport->SetNumberField(TEXT("coveredOpcodeCount"), CoveredOpcodes.Num());
		CovReport->SetNumberField(TEXT("totalOpcodeCount"), ValidOpcodeCount);
		CovReport->SetNumberField(TEXT("opcodeCoveragePercent"), OpcodeCoveragePct);
		CovReport->SetArrayField(TEXT("coveredOpcodes"), CoveredOpcodes);
		CovReport->SetArrayField(TEXT("uncoveredOpcodes"), UncoveredOpcodes);

		FString CovJson;
		const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> CovWriter =
			TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&CovJson);
		REQUIRE(FJsonSerializer::Serialize(CovReport, CovWriter));
		const FString CovPath = AngelscriptJITTestCatalog::ResolveCoverageReportPath();
		REQUIRE(FFileHelper::SaveStringToFile(CovJson, *CovPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
	}
}

TEST_CASE("AngelscriptJITGen.StaticJIT.CompatibleWithOptimizedByteCodeImage", "[JITGen][StaticJIT]")
{
	UAngelscriptSettings& Settings = UAngelscriptSettings::Get();
	const bool bPrevOpt = Settings.bOptimizeByteCode;
	Settings.bOptimizeByteCode = true;
	ON_SCOPE_EXIT { Settings.bOptimizeByteCode = bPrevOpt; };

	StaticJITGenTestsPrivate::FCompiledSuiteOwner Suite;
	FString CompileError;
	const bool bCompiled = Suite.CompileCuratedOnlySuite(TEXT("/Script/AngelscriptJITOptSuite"), CompileError);
	INFO(TCHAR_TO_UTF8(*CompileError));
	REQUIRE(bCompiled);

	const FAngelscriptJITLibraryGenerationSettings BcSettings =
		StaticJITGenTestsPrivate::MakeProviderSettings(
			TEXT("AngelscriptJITTests.OptimizedBytecode"),
			TEXT("ASJIT_OptBytecode"),
			TEXT("OptBytecode"));
	FAngelscriptStaticJITGeneratorOutput OptOutput;
	FString OptError;
	const bool bOk = StaticJITGenTestsPrivate::GenerateForBackend(
		Suite, FAngelscriptStaticJITBackendId::Bytecode(), BcSettings, OptOutput, OptError);
	INFO(TCHAR_TO_UTF8(*OptError));
	REQUIRE(bOk);
	CHECK(OptOutput.bHasProviderOutput);
	CHECK(OptOutput.ProviderOutput.Functions.Num() > 0);
}

TEST_CASE("AngelscriptJITGen.StaticJIT.IncrementalSingleFileDirtyPublish", "[JITGen][StaticJIT]")
{
	StaticJITGenTestsPrivate::FCompiledSuiteOwner Suite;
	FString CompileError;
	REQUIRE(Suite.CompileCuratedOnlySuite(TEXT("/Script/AngelscriptJITIncSuite"), CompileError));

	const FAngelscriptJITLibraryGenerationSettings BcSettings =
		StaticJITGenTestsPrivate::MakeProviderSettings(
			TEXT("AngelscriptJITTests.Incremental"),
			TEXT("ASJIT_Incremental"),
			TEXT("Incremental"));
	FAngelscriptStaticJITGeneratorOutput Out;
	FString GenError;
	REQUIRE(StaticJITGenTestsPrivate::GenerateForBackend(
		Suite, FAngelscriptStaticJITBackendId::Bytecode(), BcSettings, Out, GenError));
	REQUIRE(Out.bHasProviderOutput);

	const FString TempDir = FPaths::ConvertRelativePathToFull(
		AngelscriptJITTestCatalog::ResolveAdmissionCacheDir() / TEXT("incremental-publish-proof"));
	IFileManager::Get().DeleteDirectory(*TempDir, false, true);
	IFileManager::Get().MakeDirectory(*TempDir, true);
	ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*TempDir, false, true); };

	// Pass 1: clean publish writes all files
	const FAngelscriptJITGeneratedFilePublication Pass1 =
		FAngelscriptJITGeneratedFileStore::Publish(TempDir, Out.ProviderOutput);
	INFO(TCHAR_TO_UTF8(*Pass1.Error));
	REQUIRE(Pass1.bSuccess);
	REQUIRE(Pass1.WrittenFiles.Num() >= 5);
	REQUIRE(Pass1.UnchangedFiles.Num() == 0);

	// Pass 2: unchanged publish writes 0 files
	const FAngelscriptJITGeneratedFilePublication Pass2 =
		FAngelscriptJITGeneratedFileStore::Publish(TempDir, Out.ProviderOutput);
	INFO(TCHAR_TO_UTF8(*Pass2.Error));
	REQUIRE(Pass2.bSuccess);
	CHECK(Pass2.WrittenFiles.Num() == 0);
	CHECK(Pass2.UnchangedFiles.Num() == Pass1.WrittenFiles.Num());

	// Pass 3: dirty exactly 1 generated .jit.cpp file (keeping its generated header) -> republish rewrites ONLY that 1 file
	TArray<FString> JitFiles;
	IFileManager::Get().FindFiles(JitFiles, *(TempDir / TEXT("*.jit.cpp")), true, false);
	REQUIRE(JitFiles.Num() >= 5);
	const FString DirtyFile = TempDir / JitFiles[0];
	FString ExistingContent;
	REQUIRE(FFileHelper::LoadFileToString(ExistingContent, *DirtyFile));
	ExistingContent += TEXT("\n// incremental-dirty-marker\n");
	REQUIRE(FFileHelper::SaveStringToFile(ExistingContent, *DirtyFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));

	const FAngelscriptJITGeneratedFilePublication Pass3 =
		FAngelscriptJITGeneratedFileStore::Publish(TempDir, Out.ProviderOutput);
	INFO(TCHAR_TO_UTF8(*Pass3.Error));
	REQUIRE(Pass3.bSuccess);
	CHECK(Pass3.WrittenFiles.Num() == 1);
	CHECK(Pass3.UnchangedFiles.Num() == Pass1.WrittenFiles.Num() - 1);
}

TEST_CASE("AngelscriptJITGen.StaticJIT.InMemorySourcesDefaultsModuleCacheOff", "[AngelscriptJITGen][StaticJIT]")
{
	const FString TempCacheDir = FPaths::ConvertRelativePathToFull(
		AngelscriptJITTestCatalog::ResolveAdmissionCacheDir() / TEXT("inmem-cache-isolation-proof"));
	IFileManager::Get().DeleteDirectory(*TempCacheDir, false, true);
	ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*TempCacheDir, false, true); };

	const FString ScriptText = TEXT("int InMemCacheProbe() { return 42; }\n");
	FTCHARToUTF8 Utf8(*ScriptText);
	FAngelscriptInMemorySource MemSrc;
	MemSrc.VirtualPath = TEXT("InMemCacheProbe.as");
	MemSrc.SourceBytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());

	// 1. Default (bEnableModuleCache unset) with InMemorySources must NOT read/write disk ModuleCache,
	//    even in a real non-automation host (GIsAutomationTesting == false).
	{
		TGuardValue<bool> NonAutomationHostGuard(GIsAutomationTesting, false);
		FAngelscriptEngineConfig Config;
		Config.Purpose = EAngelscriptEnginePurpose::Runtime;
		TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(Config, FAngelscriptEngineDependencies{});
		ON_SCOPE_EXIT { Engine->Shutdown(); };

		FAngelscriptEngineStartupRequest Req{ true, true };
		Req.InMemorySources.Add(MemSrc);
		Req.ScriptPackageName = TEXT("/Script/AngelscriptInMemCacheDefaultOff");
		Req.CacheOverlayRootOverride = TempCacheDir;
		Req.bSynchronousCacheWrite = true;
		Engine->Start(Req);
		INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
		REQUIRE(Engine->IsReady());

		TArray<FString> CacheFiles;
		IFileManager::Get().FindFilesRecursive(CacheFiles, *TempCacheDir, TEXT("*"), true, false);
		CHECK(CacheFiles.Num() == 0);
	}

	// 2. Explicit bEnableModuleCache = true is still respected
	{
		FAngelscriptEngineConfig Config;
		Config.Purpose = EAngelscriptEnginePurpose::Runtime;
		TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(Config, FAngelscriptEngineDependencies{});
		ON_SCOPE_EXIT { Engine->Shutdown(); };

		FAngelscriptEngineStartupRequest Req{ true, true };
		Req.InMemorySources.Add(MemSrc);
		Req.ScriptPackageName = TEXT("/Script/AngelscriptInMemCacheExplicitOn");
		Req.CacheOverlayRootOverride = TempCacheDir;
		Req.bEnableModuleCache = true;
		Req.bSynchronousCacheWrite = true;
		Engine->Start(Req);
		INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
		REQUIRE(Engine->IsReady());

		TArray<FString> CacheFiles;
		IFileManager::Get().FindFilesRecursive(CacheFiles, *TempCacheDir, TEXT("*"), true, false);
		CHECK(CacheFiles.Num() > 0);
	}
}

TEST_CASE("AngelscriptJITGen.StaticJIT.ExecutionHashDistinguishesNativeCallSysTargets", "[AngelscriptJITGen][StaticJIT]")
{
	auto MakeMemSource = [](const TCHAR* VirtualPath, const TCHAR* Text)
	{
		FTCHARToUTF8 Utf8(Text);
		FAngelscriptInMemorySource Src;
		Src.VirtualPath = VirtualPath;
		Src.SourceBytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
		return Src;
	};

	FAngelscriptStaticJITGenerationProfile GenProfile;
	FString ProfileError;
	REQUIRE(FAngelscriptStaticJITGenerationProfile::TryCreate(
		FAngelscriptStaticJITBackendId::Bytecode(),
		EAngelscriptJITTargetProfile::GameDevelopment,
		GenProfile,
		&ProfileError));

	FAngelscriptEngineConfig EngineConfig;
	GenProfile.ApplyToEngineConfig(EngineConfig);
	TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
	ON_SCOPE_EXIT { Engine->Shutdown(); };

	FAngelscriptEngineStartupRequest Req{ true, true };
	Req.InMemorySources.Add(MakeMemSource(TEXT("CallSysHashA.as"), TEXT("double Compute(double x) { return Math::Sin(x); }\n")));
	Req.InMemorySources.Add(MakeMemSource(TEXT("CallSysHashB.as"), TEXT("double Compute(double x) { return Math::Cos(x); }\n")));
	Req.ScriptPackageName = TEXT("/Script/AngelscriptCallSysHashProof");
	Engine->Start(Req);
	INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
	REQUIRE(Engine->IsReady());

	const TSharedPtr<const FAngelscriptStaticJITGenerationSnapshot, ESPMode::ThreadSafe> Snapshot =
		Engine->GetStaticJITGenerationSnapshot();
	REQUIRE(Snapshot.IsValid());

	TMap<FString, FString> ModKeyToName;
	for (const FAngelscriptStaticJITGenerationModule& Mod : Snapshot->Modules)
	{
		ModKeyToName.Add(Mod.ModuleKey.Hash.ToHexString(), Mod.CanonicalModuleName);
	}
	FAngelscriptHash256 HashA;
	FAngelscriptHash256 HashB;
	bool bFoundA = false;
	bool bFoundB = false;
	for (const FAngelscriptStaticJITGenerationFunction& Fn : Snapshot->Functions)
	{
		const FString* ModNamePtr = ModKeyToName.Find(Fn.ModuleKey.Hash.ToHexString());
		if (ModNamePtr == nullptr) continue;
		const FString& ModName = *ModNamePtr;
		if (ModName == TEXT("CallSysHashA") && Fn.CanonicalDeclaration.Contains(TEXT("Compute")))
		{
			HashA = Fn.ExecutionHash;
			bFoundA = true;
		}
		else if (ModName == TEXT("CallSysHashB") && Fn.CanonicalDeclaration.Contains(TEXT("Compute")))
		{
			HashB = Fn.ExecutionHash;
			bFoundB = true;
		}
	}
	REQUIRE(bFoundA);
	REQUIRE(bFoundB);
	CHECK(!(HashA == HashB));
}

TEST_CASE("AngelscriptJITGen.StaticJIT.ParallelAndSingleThreadedByteIdentical", "[JITGen][StaticJIT]")
{
	StaticJITGenTestsPrivate::FCompiledSuiteOwner Suite;
	FString CompileError;
	const bool bCompiled = Suite.CompileCuratedOnlySuite(
		TEXT("/Script/AngelscriptJITParallelDeterminism"), CompileError, FAngelscriptStaticJITBackendId::TypedAST());
	INFO(TCHAR_TO_UTF8(*CompileError));
	REQUIRE(bCompiled);

	IConsoleVariable* ThreadingCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Threading.Enabled"));
	REQUIRE(ThreadingCVar != nullptr);
	const int32 SavedThreading = ThreadingCVar->GetInt();
	ON_SCOPE_EXIT { ThreadingCVar->Set(SavedThreading); };

	const FAngelscriptJITLibraryGenerationSettings Settings =
		StaticJITGenTestsPrivate::MakeProviderSettings(
			TEXT("AngelscriptJITParallelDeterminism"),
			TEXT("ASJIT_Determinism"),
			TEXT("Determinism"));

	FAngelscriptStaticJITGeneratorOutput SingleOut;
	FString SingleErr;
	ThreadingCVar->Set(0);
	const bool bSingleOk = StaticJITGenTestsPrivate::GenerateForBackend(
		Suite, FAngelscriptStaticJITBackendId::TypedAST(), Settings, SingleOut, SingleErr);
	INFO(TCHAR_TO_UTF8(*SingleErr));
	REQUIRE(bSingleOk);

	FAngelscriptStaticJITGeneratorOutput ParallelOut;
	FString ParallelErr;
	ThreadingCVar->Set(1);
	const bool bParallelOk = StaticJITGenTestsPrivate::GenerateForBackend(
		Suite, FAngelscriptStaticJITBackendId::TypedAST(), Settings, ParallelOut, ParallelErr);
	INFO(TCHAR_TO_UTF8(*ParallelErr));
	REQUIRE(bParallelOk);

	CHECK(SingleOut.ProviderOutput.ProviderGeneration == ParallelOut.ProviderOutput.ProviderGeneration);
	CHECK(SingleOut.ProviderOutput.ArtifactSetDigest == ParallelOut.ProviderOutput.ArtifactSetDigest);
	REQUIRE(SingleOut.ProviderOutput.Files.Num() == ParallelOut.ProviderOutput.Files.Num());
	for (int32 i = 0; i < SingleOut.ProviderOutput.Files.Num(); ++i)
	{
		CHECK(SingleOut.ProviderOutput.Files[i].RelativePath == ParallelOut.ProviderOutput.Files[i].RelativePath);
		CHECK(SingleOut.ProviderOutput.Files[i].Content == ParallelOut.ProviderOutput.Files[i].Content);
	}
}

TEST_CASE("AngelscriptJITGen.StaticJIT.StableModuleToShardIsolation", "[JITGen][StaticJIT]")
{
	auto MakeSampleOutput = [](bool bIncludeExtraModule) -> FAngelscriptJITGenerationOutput
	{
		FAngelscriptJITGenerationOutput Out;
		for (int32 i = 0; i < 40; ++i)
		{
			FAngelscriptJITGeneratedFile F;
			F.Kind = EAngelscriptJITGeneratedFileKind::ModuleSource;
			F.RelativePath = FString::Printf(TEXT("Mod_%03d.GameDevelopment.jit.cpp"), i);
			F.Content = FString::Printf(TEXT("// body %d\n"), i);
			Out.Files.Add(MoveTemp(F));
		}
		if (bIncludeExtraModule)
		{
			FAngelscriptJITGeneratedFile Extra;
			Extra.Kind = EAngelscriptJITGeneratedFileKind::ModuleSource;
			Extra.RelativePath = TEXT("Mod_015_Inserted.GameDevelopment.jit.cpp");
			Extra.Content = TEXT("// inserted body\n");
			Out.Files.Add(MoveTemp(Extra));
		}
		StaticJITGenTestsPrivate::ShardProviderModuleSources(Out, TEXT("ASJIT_Test"), 16);
		return Out;
	};

	const FAngelscriptJITGenerationOutput BaseOut = MakeSampleOutput(false);
	const FAngelscriptJITGenerationOutput WithExtraOut = MakeSampleOutput(true);
	REQUIRE(BaseOut.Files.Num() == 16);
	REQUIRE(WithExtraOut.Files.Num() == 16);

	int32 ChangedShards = 0;
	for (int32 s = 0; s < 16; ++s)
	{
		if (BaseOut.Files[s].Content != WithExtraOut.Files[s].Content)
		{
			++ChangedShards;
		}
	}
	CHECK(ChangedShards == 1);
}

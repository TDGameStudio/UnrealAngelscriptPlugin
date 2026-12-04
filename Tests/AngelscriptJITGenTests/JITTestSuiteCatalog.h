/*
   Shared StaticJIT test suite catalog consumed by both AngelscriptJITGenTests
   and AngelscriptJITRunTests so both modules always compile and verify the exact
   same AngelscriptTestCore scripts (single source of truth; zero inline scripts),
   provider namespaces, coverage report, and handoff manifest.
*/
#pragma once

#include "CoreMinimal.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace AngelscriptTest::JITMatrix
{
	ANGELSCRIPTTESTCORE_API void ForceLinkJITMatrixTestCode();
}

namespace AngelscriptTest::JITPerf
{
	ANGELSCRIPTTESTCORE_API void ForceLinkJITPerfBenchmarks();
}

namespace AngelscriptJITTestCatalog
{
	enum class EJITCorpusProfile : uint8
	{
		Default = 0,
		Full = 1,
	};

	struct FCuratedTestCodeEntry
	{
		const TCHAR* SuiteId;
		const TCHAR* CaseId;
		const TCHAR* FileTag;
		const TCHAR* VersionTag;
		const TCHAR* VirtualFilename;
	};

	struct FAutoCorpusEntry
	{
		FString Domain; // "Language", "Containers", "Unreal"
		FString FileTag;
		FString VersionTag;
		FString CaseId;
		FString VirtualFilename;
		TArray<uint8> SourceBytes;
	};

	struct FSkippedCorpusEntry
	{
		FString Domain;
		FString FileTag;
		FString VersionTag;
		FString Reason;
	};

	inline EJITCorpusProfile GetActiveCorpusProfile()
	{
		const FString EnvVal = FPlatformMisc::GetEnvironmentVariable(TEXT("ANGELSCRIPT_JIT_CORPUS_PROFILE"));
		if (EnvVal.Equals(TEXT("Full"), ESearchCase::IgnoreCase))
		{
			return EJITCorpusProfile::Full;
		}
		return EJITCorpusProfile::Default;
	}

	inline const TCHAR* CorpusProfileToString(EJITCorpusProfile Profile)
	{
		return Profile == EJITCorpusProfile::Full ? TEXT("Full") : TEXT("Default");
	}

	inline TConstArrayView<FCuratedTestCodeEntry> GetCuratedEntries()
	{
		static const FCuratedTestCodeEntry Entries[] = {
			// CoreCurated (existing AngelscriptTestCore scripts)
			{ TEXT("CoreCurated"), TEXT("ControlFlow_If"), TEXT("Language/ControlFlow/If"), TEXT("if"), TEXT("JITSuite_ControlFlow_If.as") },
			{ TEXT("CoreCurated"), TEXT("ControlFlow_While"), TEXT("Language/ControlFlow/While"), TEXT("while"), TEXT("JITSuite_ControlFlow_While.as") },
			{ TEXT("CoreCurated"), TEXT("ControlFlow_Switch"), TEXT("Language/ControlFlow/Switch"), TEXT("switch-basic"), TEXT("JITSuite_ControlFlow_Switch.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_Int"), TEXT("Containers/TArray/AddAndOrder"), TEXT("AddAndOrder"), TEXT("JITSuite_TArray_Int.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_FVector"), TEXT("Containers/TArray/AddAndOrderFVector"), TEXT("AddAndOrderFVector"), TEXT("JITSuite_TArray_FVector.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_FString"), TEXT("Containers/TArray/AddAndOrderFString"), TEXT("AddAndOrderFString"), TEXT("JITSuite_TArray_FString.as") },

			// 11-Dimension StaticJIT Matrix (registered in Source/AngelscriptTestCore/TestCode/JIT/JITMatrixTestCode.cpp)
			{ TEXT("D1_Primitives"), TEXT("D1_PrimitivesAndOperators"), TEXT("JIT/D1_Primitives"), TEXT("D1_Primitives"), TEXT("JITSuite_D1_Primitives.as") },
			{ TEXT("D2_ControlFlow"), TEXT("D2_ControlFlowAndScopes"), TEXT("JIT/D2_ControlFlow"), TEXT("D2_ControlFlow"), TEXT("JITSuite_D2_ControlFlow.as") },
			{ TEXT("D3_FunctionsABI"), TEXT("D3_FunctionsAndABI"), TEXT("JIT/D3_FunctionsABI"), TEXT("D3_FunctionsABI"), TEXT("JITSuite_D3_FunctionsABI.as") },
			{ TEXT("D4_OOP"), TEXT("D4_OOPAndPolymorphism"), TEXT("JIT/D4_OOP"), TEXT("D4_OOP"), TEXT("JITSuite_D4_OOP.as") },
			{ TEXT("D5_GlobalsStrings"), TEXT("D5_GlobalsAndStrings"), TEXT("JIT/D5_GlobalsStrings"), TEXT("D5_GlobalsStrings"), TEXT("JITSuite_D5_GlobalsStrings.as") },
			{ TEXT("D6_DelegatesEvents"), TEXT("D6_DelegatesAndEvents"), TEXT("JIT/D6_DelegatesEvents"), TEXT("D6_DelegatesEvents"), TEXT("JITSuite_D6_DelegatesEvents.as") },
			{ TEXT("D7_UEContainers"), TEXT("D7_UEContainers"), TEXT("JIT/D7_UEContainers"), TEXT("D7_UEContainers"), TEXT("JITSuite_D7_UEContainers.as") },
			{ TEXT("D8_UnrealMathReflection"), TEXT("D8_UnrealMathAndReflection"), TEXT("JIT/D8_UnrealMathReflection"), TEXT("D8_UnrealMathReflection"), TEXT("JITSuite_D8_UnrealMathReflection.as") },
			{ TEXT("D9_Exceptions"), TEXT("D9_ExceptionsAndUnwinding"), TEXT("JIT/D9_Exceptions"), TEXT("D9_Exceptions"), TEXT("JITSuite_D9_Exceptions.as") },
			{ TEXT("D10_ExpandedLanguage"), TEXT("D10_ExpandedLanguage"), TEXT("JIT/D10_ExpandedLanguage"), TEXT("D10_ExpandedLanguage"), TEXT("JITSuite_D10_ExpandedLanguage.as") },
			{ TEXT("D11_ExpandedUEAndABI"), TEXT("D11_ExpandedUEAndABI"), TEXT("JIT/D11_ExpandedUEAndABI"), TEXT("D11_ExpandedUEAndABI"), TEXT("JITSuite_D11_ExpandedUEAndABI.as") },
			{ TEXT("D12_OpcodeCoverage"), TEXT("D12_OpcodeCoverage"), TEXT("JIT/D12_OpcodeCoverage"), TEXT("D12_OpcodeCoverage"), TEXT("JITSuite_D12_OpcodeCoverage.as") },

			// Wave 3 Performance Benchmarks (registered in Source/AngelscriptTestCore/TestCode/JIT/JITPerfBenchmarks.cpp)
			{ TEXT("JITPerf"), TEXT("JITPerf_ScalarLoop"), TEXT("JITPerf/ScalarLoop"), TEXT("ScalarLoop"), TEXT("JITPerf_ScalarLoop.as") },
			{ TEXT("JITPerf"), TEXT("JITPerf_RecursionCall"), TEXT("JITPerf/RecursionCall"), TEXT("RecursionCall"), TEXT("JITPerf_RecursionCall.as") },
			{ TEXT("JITPerf"), TEXT("JITPerf_UnrealMath"), TEXT("JITPerf/UnrealMath"), TEXT("UnrealMath"), TEXT("JITPerf_UnrealMath.as") },
			{ TEXT("JITPerf"), TEXT("JITPerf_Containers"), TEXT("JITPerf/Containers"), TEXT("Containers"), TEXT("JITPerf_Containers.as") },
			{ TEXT("JITPerf"), TEXT("JITPerf_StringOps"), TEXT("JITPerf/StringOps"), TEXT("StringOps"), TEXT("JITPerf_StringOps.as") },
		};
		return MakeArrayView(Entries);
	}

	inline const TCHAR* GetBytecodeProviderName()
	{
		return TEXT("AngelscriptJITSuiteBytecode");
	}

	inline const TCHAR* GetTypedASTProviderName()
	{
		return TEXT("AngelscriptJITSuiteTypedAST");
	}

	inline const TCHAR* GetBytecodeNamespace()
	{
		return TEXT("ASJIT_Bytecode");
	}

	inline const TCHAR* GetTypedASTNamespace()
	{
		return TEXT("ASJIT_TypedAST");
	}

	inline FString ResolvePluginTestsDir()
	{
		FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::GetPath(FString(__FILE__)) / TEXT(".."));
		FPaths::NormalizeDirectoryName(Dir);
		return Dir;
	}

	inline FString ResolveGeneratedRootDir()
	{
		return ResolvePluginTestsDir() / TEXT("AngelscriptJITRunTests/Generated");
	}

	inline FString ResolveBytecodeGeneratedDir()
	{
		return ResolveGeneratedRootDir() / TEXT("Bytecode");
	}

	inline FString ResolveTypedASTGeneratedDir()
	{
		return ResolveGeneratedRootDir() / TEXT("TypedAST");
	}

	inline FString ResolveManifestPath()
	{
		return ResolveGeneratedRootDir() / TEXT("JITTestHandoffManifest.json");
	}

	inline FString ResolveCoverageReportPath()
	{
		return ResolveGeneratedRootDir() / TEXT("JITCoverageReport.json");
	}

	inline FString ResolvePerfReportPath()
	{
		return ResolveGeneratedRootDir() / TEXT("JITPerfReport.json");
	}

	inline FString ResolveSharedScriptStageDir()
	{
		FString RepoRoot = FPaths::ConvertRelativePathToFull(
			ResolvePluginTestsDir() / TEXT("../../../.."));
		FPaths::NormalizeDirectoryName(RepoRoot);
		return RepoRoot / TEXT("Saved/AgentTemp/jit-tests/shared-scripts");
	}

	inline FString ResolveCuratedOnlyStageDir()
	{
		FString RepoRoot = FPaths::ConvertRelativePathToFull(
			ResolvePluginTestsDir() / TEXT("../../../.."));
		FPaths::NormalizeDirectoryName(RepoRoot);
		return RepoRoot / TEXT("Saved/AgentTemp/jit-tests/curated-scripts");
	}

	inline bool WriteFileIfChanged(const FString& DestPath, TConstArrayView<uint8> SourceBytes, FString& OutError)
	{
		TArray<uint8> ExistingBytes;
		const bool bMatchesExisting =
			FPaths::FileExists(DestPath)
			&& FFileHelper::LoadFileToArray(ExistingBytes, *DestPath)
			&& ExistingBytes.Num() == SourceBytes.Num()
			&& (SourceBytes.Num() == 0 || FMemory::Memcmp(ExistingBytes.GetData(), SourceBytes.GetData(), SourceBytes.Num()) == 0);
		if (!bMatchesExisting)
		{
			if (!FFileHelper::SaveArrayToFile(SourceBytes, *DestPath))
			{
				OutError = FString::Printf(TEXT("Failed to write %s"), *DestPath);
				return false;
			}
		}
		return true;
	}

	inline FString SanitizeIdentifier(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len());
		for (TCHAR Ch : In)
		{
			if (FChar::IsAlnum(Ch) || Ch == TEXT('_'))
			{
				Out.AppendChar(Ch);
			}
			else
			{
				Out.AppendChar(TEXT('_'));
			}
		}
		if (Out.Len() > 48)
		{
			Out.LeftInline(48);
		}
		return Out;
	}

	inline bool ShouldSkipCorpusByStaticFilter(
		const FString& Domain,
		const FString& FileTag,
		const FString& VersionTag,
		const FString& SourceText,
		FString& OutReason)
	{
		auto ContainsAnyCI = [](const FString& Haystack, std::initializer_list<const TCHAR*> Needles) -> bool
		{
			for (const TCHAR* Needle : Needles)
			{
				if (Haystack.Contains(Needle, ESearchCase::IgnoreCase))
				{
					return true;
				}
			}
			return false;
		};

		if (ContainsAnyCI(FileTag, {
			TEXT("CompileFail"), TEXT("ParseFail"), TEXT("Error"), TEXT("Invalid"),
			TEXT("Diagnostic"), TEXT("Deprecation"), TEXT("APlayerController"),
			TEXT("AVolume"), TEXT("WorldContext"), TEXT("AssetRegistry"),
			TEXT("AssetManager"), TEXT("FFileHelper"), TEXT("FCommandLine"),
			TEXT("GameplayDebugger"), TEXT("ActorClass"), TEXT("BlueprintEvent"),
			TEXT("FActorSpawnParameters"), TEXT("FBodyInstance"), TEXT("FCollision") }))
		{
			OutReason = TEXT("StaticFilter:FileTag");
			return true;
		}
		if (ContainsAnyCI(VersionTag, {
			TEXT("CompileFail"), TEXT("ParseFail"), TEXT("error"), TEXT("invalid") }))
		{
			OutReason = TEXT("StaticFilter:VersionTag");
			return true;
		}
		if (SourceText.TrimStartAndEnd().IsEmpty())
		{
			OutReason = TEXT("StaticFilter:EmptySource");
			return true;
		}
		// Skip scripts requiring test harness objects, live UWorld/Editor, disk I/O, or UPackage-level reflected type declarations
		// (which would collide across independent test modules sharing one UPackage).
		if (ContainsAnyCI(SourceText, {
			TEXT("UUnitTest"), TEXT("FUnitTest"), TEXT("GetWorld("), TEXT("SpawnActor"),
			TEXT("GEditor"), TEXT("LoadObject"), TEXT("StaticLoadObject"),
			TEXT("UCLASS"), TEXT("USTRUCT"), TEXT("UENUM"), TEXT("UPROPERTY"), TEXT("UFUNCTION"),
			TEXT("DECLARE_DYNAMIC_"), TEXT("#include"), TEXT("import "), TEXT("BlueprintEvent"),
			TEXT("FFileHelper::"), TEXT("IFileManager"), TEXT("FConsoleVariable"), TEXT("FConsoleCommand"),
			TEXT("FOverlapResult"), TEXT("OverlapMulti"), TEXT("LineTrace"), TEXT("SweepMulti"), TEXT("ComponentSweep"),
			TEXT(" is null"), TEXT("!is null"),
			TEXT("RemoveAtSwap"), TEXT("struct\n"), TEXT("struct\r\n"), TEXT("class\n"), TEXT("class\r\n") }))
		{
			OutReason = TEXT("StaticFilter:UnsupportedHostOrReflectedDecl");
			return true;
		}
		// Skip Unreal doc-comment artifacts where CodeGenTool left an uncommented signature line (e.g. "FVector Box.Min;")
		if (Domain == TEXT("Unreal") && SourceText.Contains(TEXT("*/\n//\n\n ")))
		{
			OutReason = TEXT("StaticFilter:UncommentedDocSignature");
			return true;
		}
		// Skip scripts that derive from UObject/AActor/UActorComponent in auto-corpus (already covered in D4/D6/D8/D11)
		if (Domain != TEXT("Containers") && ContainsAnyCI(SourceText, {
			TEXT(": UObject"), TEXT(": AActor"), TEXT(": UActorComponent"), TEXT(": USceneComponent") }))
		{
			OutReason = TEXT("StaticFilter:UObjectSubclassInAutoCorpus");
			return true;
		}
		return false;
	}

	inline void DiscoverAutoCorpusCandidates(
		EJITCorpusProfile Profile,
		TArray<FAutoCorpusEntry>& OutEntries,
		TArray<FSkippedCorpusEntry>& OutSkipped)
	{
		OutEntries.Reset();
		OutSkipped.Reset();

		AngelscriptTest::JITMatrix::ForceLinkJITMatrixTestCode();
		AngelscriptTest::JITPerf::ForceLinkJITPerfBenchmarks();
		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}

		// Track curated FileTag::VersionTag so we don't duplicate them
		TSet<FString> CuratedKeys;
		for (const FCuratedTestCodeEntry& E : GetCuratedEntries())
		{
			CuratedKeys.Add(FString::Printf(TEXT("%s::%s"), E.FileTag, E.VersionTag));
		}

		// Domain caps for Default profile (keeps default run >= 1,000 cases / >= 1,500 functions while fast to compile).
		// Full profile removes caps to pull the entire eligible corpus (>= 2,500 cases).
		struct FDomainSpec
		{
			const TCHAR* Topic;
			int32 DefaultMaxCases;
		};
		const FDomainSpec Domains[] = {
			{ TEXT("Language"),   Profile == EJITCorpusProfile::Full ? MAX_int32 : 500 },
			{ TEXT("Containers"), Profile == EJITCorpusProfile::Full ? MAX_int32 : 1150 },
			{ TEXT("Unreal"),     Profile == EJITCorpusProfile::Full ? MAX_int32 : 1100 },
		};

		int32 GlobalIdx = 0;
		for (const FDomainSpec& Spec : Domains)
		{
			TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
			const FString TopicStr(Spec.Topic);
			const AngelscriptTest::FAngelscriptTestStatus FindStatus = Catalog.FindFiles({ TopicStr }, Files);
			if (!FindStatus.IsSuccess())
			{
				continue;
			}
			Files.Sort([](const AngelscriptTest::FAngelscriptTestFileMeta& A, const AngelscriptTest::FAngelscriptTestFileMeta& B)
			{
				return A.Tag < B.Tag;
			});

			// Gather all eligible candidates for this domain first so Default profile can stride evenly across all subdirs/files
			TArray<FAutoCorpusEntry> DomainCandidates;
			for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
			{
				if (!FileMeta.Tag.StartsWith(TopicStr + TEXT("/")))
				{
					continue;
				}
				TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
				const AngelscriptTest::FAngelscriptTestStatus CaseStatus = Catalog.FindCases(FileMeta.Tag, {}, Cases);
				if (!CaseStatus.IsSuccess())
				{
					continue;
				}
				for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
				{
					const FString VersionTag = Case.GetVersionMeta().Tag;
					const FString Key = FString::Printf(TEXT("%s::%s"), *FileMeta.Tag, *VersionTag);
					if (CuratedKeys.Contains(Key))
					{
						continue;
					}
					const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
					const TConstArrayView<uint8> Bytes = Source.GetBytes();
					FUTF8ToTCHAR Utf8Conv(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
					const FString SourceText(Utf8Conv.Length(), Utf8Conv.Get());

					FString SkipReason;
					if (ShouldSkipCorpusByStaticFilter(TopicStr, FileMeta.Tag, VersionTag, SourceText, SkipReason))
					{
						OutSkipped.Add({ TopicStr, FileMeta.Tag, VersionTag, SkipReason });
						continue;
					}

					FAutoCorpusEntry Entry;
					Entry.Domain = TopicStr;
					Entry.FileTag = FileMeta.Tag;
					Entry.VersionTag = VersionTag;
					Entry.SourceBytes.Append(Bytes.GetData(), Bytes.Num());
					DomainCandidates.Add(MoveTemp(Entry));
				}
			}

			// Deterministic selection: take all if <= DefaultMaxCases, otherwise evenly strided across sorted files/subdomains
			const int32 Total = DomainCandidates.Num();
			const int32 Target = FMath::Min(Total, Spec.DefaultMaxCases);
			for (int32 i = 0; i < Target; ++i)
			{
				const int32 PickIdx = (Target == Total)
					? i
					: static_cast<int32>((static_cast<int64>(i) * Total) / Target);
				FAutoCorpusEntry& Pick = DomainCandidates[PickIdx];
				++GlobalIdx;
				const FString ShortTag = SanitizeIdentifier(Pick.FileTag + TEXT("_") + Pick.VersionTag);
				const FString ModBase = FString::Printf(TEXT("JITAuto_%s_%04d"), *Pick.Domain, GlobalIdx);
				Pick.CaseId = FString::Printf(TEXT("Auto_%s_%04d_%s"), *Pick.Domain, GlobalIdx, *ShortTag);
				Pick.VirtualFilename = ModBase + TEXT(".as");

				// Wrap every auto-discovered corpus module in its own unique namespace so independent
				// test files declaring the same helper class/enum/function name never collide with asALREADY_REGISTERED.
				const FString OpenNs = FString::Printf(TEXT("namespace %s\n{\n"), *ModBase);
				const FString CloseNs = TEXT("\n}\n");
				FTCHARToUTF8 OpenUtf8(*OpenNs);
				FTCHARToUTF8 CloseUtf8(*CloseNs);
				TArray<uint8> Wrapped;
				Wrapped.Reserve(OpenUtf8.Length() + Pick.SourceBytes.Num() + CloseUtf8.Length());
				Wrapped.Append(reinterpret_cast<const uint8*>(OpenUtf8.Get()), OpenUtf8.Length());
				Wrapped.Append(Pick.SourceBytes);
				Wrapped.Append(reinterpret_cast<const uint8*>(CloseUtf8.Get()), CloseUtf8.Length());
				Pick.SourceBytes = MoveTemp(Wrapped);

				OutEntries.Add(MoveTemp(Pick));
			}
		}
	}

	inline bool MaterializeCuratedOnlyScriptsToDisk(FString& OutScriptRoot, TArray<FString>& OutCaseIds, FString& OutError)
	{
		OutScriptRoot = ResolveCuratedOnlyStageDir();
		IFileManager::Get().MakeDirectory(*OutScriptRoot, true);
		OutCaseIds.Reset();

		AngelscriptTest::JITMatrix::ForceLinkJITMatrixTestCode();
		AngelscriptTest::JITPerf::ForceLinkJITPerfBenchmarks();
		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}

		TSet<FString> ActiveFilenames;
		for (const FCuratedTestCodeEntry& Entry : GetCuratedEntries())
		{
			const AngelscriptTest::FAngelscriptTestSourceResult Result = Catalog.Get(Entry.FileTag, Entry.VersionTag);
			if (!Result.IsSuccess() || Result.GetCase() == nullptr)
			{
				OutError = FString::Printf(TEXT("Missing AngelscriptTestCore entry %s::%s"), Entry.FileTag, Entry.VersionTag);
				return false;
			}
			const AngelscriptTest::FAngelscriptTestSource Source = Result.GetCase()->GetSource();
			const FString DestPath = OutScriptRoot / Entry.VirtualFilename;
			if (!WriteFileIfChanged(DestPath, Source.GetBytes(), OutError))
			{
				return false;
			}
			ActiveFilenames.Add(Entry.VirtualFilename);
			OutCaseIds.Add(Entry.CaseId);
		}

		TArray<FString> ExistingFiles;
		IFileManager::Get().FindFiles(ExistingFiles, *(OutScriptRoot / TEXT("*.as")), true, false);
		for (const FString& File : ExistingFiles)
		{
			if (!ActiveFilenames.Contains(File))
			{
				IFileManager::Get().Delete(*(OutScriptRoot / File), false, true, true);
			}
		}
		return true;
	}

	inline bool MaterializeSharedScriptsToDisk(FString& OutScriptRoot, TArray<FString>& OutCaseIds, FString& OutError)
	{
		// In AngelscriptJITRunTests, shared-scripts was already materialized & admitted by AngelscriptJITGenTests.
		// If shared-scripts has admitted .as files, preserve them; otherwise materialize curated scripts.
		OutScriptRoot = ResolveSharedScriptStageDir();
		IFileManager::Get().MakeDirectory(*OutScriptRoot, true);
		OutCaseIds.Reset();

		TArray<FString> ExistingFiles;
		IFileManager::Get().FindFiles(ExistingFiles, *(OutScriptRoot / TEXT("*.as")), true, false);
		if (ExistingFiles.Num() >= GetCuratedEntries().Num())
		{
			for (const FCuratedTestCodeEntry& Entry : GetCuratedEntries())
			{
				OutCaseIds.Add(Entry.CaseId);
			}
			return true;
		}
		return MaterializeCuratedOnlyScriptsToDisk(OutScriptRoot, OutCaseIds, OutError);
	}
}

#pragma once

#include "CoreMinimal.h"
#include "Core/AngelscriptEngine.h"
#include "Dom/JsonObject.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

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
		FString Domain; // "Language", "Generated", "Containers", "Unreal"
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

	inline const TCHAR* CorpusProfileToString(const EJITCorpusProfile Profile)
	{
		return Profile == EJITCorpusProfile::Full ? TEXT("Full") : TEXT("Default");
	}

	inline TConstArrayView<FCuratedTestCodeEntry> GetCuratedEntries()
	{
		static const FCuratedTestCodeEntry Entries[] = {
			// CoreCurated (existing AngelscriptTestCode scripts)
			{ TEXT("CoreCurated"), TEXT("ControlFlow_If"), TEXT("Language/ControlFlow/If"), TEXT("if"), TEXT("JITSuite_ControlFlow_If.as") },
			{ TEXT("CoreCurated"), TEXT("ControlFlow_While"), TEXT("Language/ControlFlow/While"), TEXT("while"), TEXT("JITSuite_ControlFlow_While.as") },
			{ TEXT("CoreCurated"), TEXT("ControlFlow_Switch"), TEXT("Language/ControlFlow/Switch"), TEXT("switch-basic"), TEXT("JITSuite_ControlFlow_Switch.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_Int"), TEXT("Containers/TArray/AddAndOrder"), TEXT("AddAndOrder"), TEXT("JITSuite_TArray_Int.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_FVector"), TEXT("Containers/TArray/AddAndOrderFVector"), TEXT("AddAndOrderFVector"), TEXT("JITSuite_TArray_FVector.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_FString"), TEXT("Containers/TArray/AddAndOrderFString"), TEXT("AddAndOrderFString"), TEXT("JITSuite_TArray_FString.as") },

			// 12-Dimension JIT Parity Matrix (Tests/TestCode/Generated/JITParity/)
			{ TEXT("D1_Primitives"), TEXT("D1_PrimitivesAndOperators"), TEXT("Generated/JITParity/Primitives"), TEXT("Primitives"), TEXT("JITSuite_D1_Primitives.as") },
			{ TEXT("D2_ControlFlow"), TEXT("D2_ControlFlowAndScopes"), TEXT("Generated/JITParity/ControlFlow"), TEXT("ControlFlow"), TEXT("JITSuite_D2_ControlFlow.as") },
			{ TEXT("D3_FunctionsABI"), TEXT("D3_FunctionsAndABI"), TEXT("Generated/JITParity/FunctionsABI"), TEXT("FunctionsABI"), TEXT("JITSuite_D3_FunctionsABI.as") },
			{ TEXT("D4_OOP"), TEXT("D4_OOPAndPolymorphism"), TEXT("Generated/JITParity/OOP"), TEXT("OOP"), TEXT("JITSuite_D4_OOP.as") },
			{ TEXT("D5_GlobalsStrings"), TEXT("D5_GlobalsAndStrings"), TEXT("Generated/JITParity/GlobalsStrings"), TEXT("GlobalsStrings"), TEXT("JITSuite_D5_GlobalsStrings.as") },
			{ TEXT("D6_DelegatesEvents"), TEXT("D6_DelegatesAndEvents"), TEXT("Generated/JITParity/DelegatesEvents"), TEXT("DelegatesEvents"), TEXT("JITSuite_D6_DelegatesEvents.as") },
			{ TEXT("D7_UEContainers"), TEXT("D7_UEContainers"), TEXT("Generated/JITParity/UEContainers"), TEXT("UEContainers"), TEXT("JITSuite_D7_UEContainers.as") },
			{ TEXT("D8_UnrealMathReflection"), TEXT("D8_UnrealMathAndReflection"), TEXT("Generated/JITParity/UnrealMathReflection"), TEXT("UnrealMathReflection"), TEXT("JITSuite_D8_UnrealMathReflection.as") },
			{ TEXT("D9_Exceptions"), TEXT("D9_ExceptionsAndUnwinding"), TEXT("Generated/JITParity/Exceptions"), TEXT("Exceptions"), TEXT("JITSuite_D9_Exceptions.as") },
			{ TEXT("D10_ExpandedLanguage"), TEXT("D10_ExpandedLanguage"), TEXT("Generated/JITParity/ExpandedLanguage"), TEXT("ExpandedLanguage"), TEXT("JITSuite_D10_ExpandedLanguage.as") },
			{ TEXT("D11_ExpandedUEAndABI"), TEXT("D11_ExpandedUEAndABI"), TEXT("Generated/JITParity/ExpandedUEAndABI"), TEXT("ExpandedUEAndABI"), TEXT("JITSuite_D11_ExpandedUEAndABI.as") },
			{ TEXT("D12_OpcodeCoverage"), TEXT("D12_OpcodeCoverage"), TEXT("Generated/JITParity/OpcodeCoverage"), TEXT("OpcodeCoverage"), TEXT("JITSuite_D12_OpcodeCoverage.as") },

			// Performance Benchmarks (Tests/TestCode/Authored/Performance/)
			{ TEXT("Performance"), TEXT("Perf_ScalarLoop"), TEXT("Performance/ScalarLoop"), TEXT("ScalarLoop"), TEXT("Perf_ScalarLoop.as") },
			{ TEXT("Performance"), TEXT("Perf_RecursionCall"), TEXT("Performance/RecursionCall"), TEXT("RecursionCall"), TEXT("Perf_RecursionCall.as") },
			{ TEXT("Performance"), TEXT("Perf_UnrealMath"), TEXT("Performance/UnrealMath"), TEXT("UnrealMath"), TEXT("Perf_UnrealMath.as") },
			{ TEXT("Performance"), TEXT("Perf_Containers"), TEXT("Performance/Containers"), TEXT("Containers"), TEXT("Perf_Containers.as") },
			{ TEXT("Performance"), TEXT("Perf_StringOps"), TEXT("Performance/StringOps"), TEXT("StringOps"), TEXT("Perf_StringOps.as") },
			{ TEXT("Performance"), TEXT("Perf_ScriptSelfCalls"), TEXT("Performance/ScriptSelfCalls"), TEXT("ScriptSelfCalls"), TEXT("Perf_ScriptSelfCalls.as") },
			{ TEXT("Performance"), TEXT("Perf_UnrealGameplayHotspots"), TEXT("Performance/UnrealGameplayHotspots"), TEXT("UnrealGameplayHotspots"), TEXT("Perf_UnrealGameplayHotspots.as") },
		};
		return MakeArrayView(Entries);
	}

	struct FDynamicPerformanceEntry
	{
		FString FileTag;
		FString VersionTag;
		FString CaseId;
		FString VirtualFilename;
		TArray<uint8> SourceBytes;
	};

	inline bool DiscoverPerformanceEntries(
		TArray<FDynamicPerformanceEntry>& OutEntries,
		FString& OutError)
	{
		OutEntries.Reset();
		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}

		TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
		const AngelscriptTest::FAngelscriptTestStatus FindStatus = Catalog.FindFiles({ TEXT("Performance") }, Files);
		if (!FindStatus.IsSuccess())
		{
			OutError = TEXT("Failed to discover @topic Performance files from FAngelscriptTestCode.");
			return false;
		}
		Files.Sort([](const AngelscriptTest::FAngelscriptTestFileMeta& A, const AngelscriptTest::FAngelscriptTestFileMeta& B)
		{
			return A.Tag < B.Tag;
		});

		for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
		{
			TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
			const AngelscriptTest::FAngelscriptTestStatus CaseStatus = Catalog.FindCases(FileMeta.Tag, {}, Cases);
			if (!CaseStatus.IsSuccess())
			{
				continue;
			}
			for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
			{
				const FString VersionTag = Case.GetVersionMeta().Tag;
				const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
				const TConstArrayView<uint8> Bytes = Source.GetBytes();
				FDynamicPerformanceEntry Entry;
				Entry.FileTag = FileMeta.Tag;
				Entry.VersionTag = VersionTag;
				Entry.CaseId = FString::Printf(TEXT("Perf_%s"), *VersionTag);
				Entry.VirtualFilename = FString::Printf(TEXT("Perf_%s.as"), *VersionTag);
				Entry.SourceBytes.Append(Bytes.GetData(), Bytes.Num());
				OutEntries.Add(MoveTemp(Entry));
			}
		}

		if (OutEntries.IsEmpty())
		{
			OutError = TEXT("Zero @topic Performance scripts discovered in FAngelscriptTestCode.");
			return false;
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
		FString& OutReason,
		TConstArrayView<FString> FileTopics = {},
		TConstArrayView<FString> VersionTopics = {})
	{
		auto HasNegativeTopic = [](TConstArrayView<FString> Topics) -> bool
		{
			for (const FString& Topic : Topics)
			{
				if (Topic.Equals(TEXT("GeneratedCompileFail"), ESearchCase::IgnoreCase)
					|| Topic.Equals(TEXT("GeneratedRuntimeFail"), ESearchCase::IgnoreCase)
					|| Topic.Equals(TEXT("CompileFail"), ESearchCase::IgnoreCase)
					|| Topic.Equals(TEXT("RuntimeFail"), ESearchCase::IgnoreCase))
				{
					return true;
				}
			}
			return false;
		};

		if (HasNegativeTopic(FileTopics) || HasNegativeTopic(VersionTopics))
		{
			OutReason = TEXT("StaticFilter:NegativeTopic");
			return true;
		}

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
			TEXT("CompileFail"), TEXT("RuntimeFail"), TEXT("ParseFail"), TEXT("Error"), TEXT("Invalid"),
			TEXT("Diagnostic"), TEXT("Deprecation"), TEXT("APlayerController"),
			TEXT("AVolume"), TEXT("WorldContext"), TEXT("AssetRegistry"),
			TEXT("AssetManager"), TEXT("FFileHelper"), TEXT("FCommandLine"),
			TEXT("GameplayDebugger"), TEXT("ActorClass"), TEXT("BlueprintEvent"),
			TEXT("FActorSpawnParameters"), TEXT("FBodyInstance"), TEXT("FCollision"),
			TEXT("Syntax/Overload") }))
		{
			OutReason = TEXT("StaticFilter:FileTag");
			return true;
		}
		if (ContainsAnyCI(VersionTag, {
			TEXT("CompileFail"), TEXT("ParseFail"), TEXT("error"), TEXT("invalid"),
			TEXT("dtor-partial"), TEXT("fe-transfer-and-lifetime") }))
		{
			OutReason = TEXT("StaticFilter:VersionTag");
			return true;
		}
		if (SourceText.TrimStartAndEnd().IsEmpty())
		{
			OutReason = TEXT("StaticFilter:EmptySource");
			return true;
		}
		if (ContainsAnyCI(SourceText, {
			TEXT("UUnitTest"), TEXT("FUnitTest"), TEXT("GetWorld("), TEXT("SpawnActor"),
			TEXT("GEditor"), TEXT("LoadObject"), TEXT("StaticLoadObject"),
			TEXT("UCLASS"), TEXT("USTRUCT"), TEXT("UENUM"), TEXT("UPROPERTY"), TEXT("UFUNCTION"),
			TEXT("DECLARE_DYNAMIC_"), TEXT("#include"), TEXT("#if"), TEXT("import "), TEXT("BlueprintEvent"),
			TEXT("FFileHelper::"), TEXT("IFileManager"), TEXT("FConsoleVariable"), TEXT("FConsoleCommand"),
			TEXT("FStringTableRegistry"),
			TEXT("FOverlapResult"), TEXT("OverlapMulti"), TEXT("LineTrace"), TEXT("SweepMulti"), TEXT("ComponentSweep"),
			TEXT("RemoveAtSwap"), TEXT("struct\n"), TEXT("struct\r\n"), TEXT("class\n"), TEXT("class\r\n") }))
		{
			OutReason = TEXT("StaticFilter:UnsupportedHostOrReflectedDecl");
			return true;
		}
		if (Domain != TEXT("Containers") && ContainsAnyCI(SourceText, {
			TEXT(": UObject"), TEXT(": AActor"), TEXT(": UActorComponent"), TEXT(": USceneComponent") }))
		{
			OutReason = TEXT("StaticFilter:UObjectSubclassInAutoCorpus");
			return true;
		}
		return false;
	}

	inline void DiscoverAutoCorpusCandidates(
		const EJITCorpusProfile Profile,
		TArray<FAutoCorpusEntry>& OutEntries,
		TArray<FSkippedCorpusEntry>& OutSkipped,
		const int32 MaxCasesOverride = MAX_int32)
	{
		OutEntries.Reset();
		OutSkipped.Reset();

		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}

		TSet<FString> CuratedKeys;
		for (const FCuratedTestCodeEntry& E : GetCuratedEntries())
		{
			CuratedKeys.Add(FString::Printf(TEXT("%s::%s"), E.FileTag, E.VersionTag));
		}

		TSet<FString> SeenKeys = CuratedKeys;
		int32 GlobalIdx = 0;

		auto AppendAutoEntry = [&OutEntries, &GlobalIdx](FAutoCorpusEntry&& Pick)
		{
			++GlobalIdx;
			const FString ShortTag = SanitizeIdentifier(Pick.FileTag + TEXT("_") + Pick.VersionTag);
			const FString ModBase = FString::Printf(TEXT("JITAuto_%s_%04d"), *Pick.Domain, GlobalIdx);
			Pick.CaseId = FString::Printf(TEXT("Auto_%s_%04d_%s"), *Pick.Domain, GlobalIdx, *ShortTag);
			Pick.VirtualFilename = ModBase + TEXT(".as");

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
		};

		// Stage 1: discover explicit @topic JIT cases directly via QueryCases without source-text guessing
		if (OutEntries.Num() < MaxCasesOverride)
		{
			AngelscriptTest::FAngelscriptTestCaseQuery JitQuery;
			JitQuery.RequiredTopics = {TEXT("JIT")};
			JitQuery.ExcludedTopics = {TEXT("CompileFail"), TEXT("RuntimeFail")};

			TArray<AngelscriptTest::FAngelscriptTestSourceCase> JitCases;
			if (Catalog.QueryCases(JitQuery, JitCases).IsSuccess())
			{
				for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : JitCases)
				{
					if (OutEntries.Num() >= MaxCasesOverride)
					{
						break;
					}

					const FString& FileTag = Case.GetFileMeta().Tag;
					const FString& VersionTag = Case.GetVersionMeta().Tag;
					const FString Key = FString::Printf(TEXT("%s::%s"), *FileTag, *VersionTag);
					if (SeenKeys.Contains(Key))
					{
						continue;
					}

					FString Domain;
					if (!FileTag.Split(TEXT("/"), &Domain, nullptr) || Domain.IsEmpty())
					{
						Domain = TEXT("JIT");
					}
					else
					{
						Domain = SanitizeIdentifier(Domain);
					}

					const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
					const TConstArrayView<uint8> Bytes = Source.GetBytes();

					FAutoCorpusEntry Entry;
					Entry.Domain = MoveTemp(Domain);
					Entry.FileTag = FileTag;
					Entry.VersionTag = VersionTag;
					Entry.SourceBytes.Append(Bytes.GetData(), Bytes.Num());
					SeenKeys.Add(Key);
					AppendAutoEntry(MoveTemp(Entry));
				}
			}
		}

		// Stage 2: backward-compatible domain fallback for unmigrated legacy files
		struct FDomainSpec
		{
			const TCHAR* Topic;
			int32 DefaultMaxCases;
		};
		const FDomainSpec Domains[] = {
			{ TEXT("Language"),   Profile == EJITCorpusProfile::Full ? MAX_int32 : 500 },
			{ TEXT("Generated"),  Profile == EJITCorpusProfile::Full ? MAX_int32 : 100 },
			{ TEXT("Containers"), Profile == EJITCorpusProfile::Full ? MAX_int32 : 1150 },
			{ TEXT("Unreal"),     Profile == EJITCorpusProfile::Full ? MAX_int32 : 1100 },
		};

		for (const FDomainSpec& Spec : Domains)
		{
			if (OutEntries.Num() >= MaxCasesOverride)
			{
				break;
			}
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
					if (SeenKeys.Contains(Key))
					{
						continue;
					}
					const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
					const TConstArrayView<uint8> Bytes = Source.GetBytes();
					FUTF8ToTCHAR Utf8Conv(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
					const FString SourceText(Utf8Conv.Length(), Utf8Conv.Get());

					FString SkipReason;
					if (ShouldSkipCorpusByStaticFilter(
						TopicStr,
						FileMeta.Tag,
						VersionTag,
						SourceText,
						SkipReason,
						FileMeta.Topics,
						Case.GetVersionMeta().Topics))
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

			const int32 Total = DomainCandidates.Num();
			const int32 Remaining = MaxCasesOverride - OutEntries.Num();
			const int32 Target = FMath::Min(FMath::Min(Total, Spec.DefaultMaxCases), Remaining);
			for (int32 i = 0; i < Target; ++i)
			{
				const int32 PickIdx = (Target == Total)
					? i
					: static_cast<int32>((static_cast<int64>(i) * Total) / Target);
				FAutoCorpusEntry& Pick = DomainCandidates[PickIdx];
				SeenKeys.Add(FString::Printf(TEXT("%s::%s"), *Pick.FileTag, *Pick.VersionTag));
				AppendAutoEntry(MoveTemp(Pick));
			}
		}
	}

	inline bool BuildEntriesInMemorySources(
		const TConstArrayView<FCuratedTestCodeEntry> Entries,
		TArray<FAngelscriptInMemorySource>& OutSources,
		TArray<FString>& OutCaseIds,
		FString& OutError)
	{
		OutSources.Reset();
		OutCaseIds.Reset();

		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}

		for (const FCuratedTestCodeEntry& Entry : Entries)
		{
			const AngelscriptTest::FAngelscriptTestSourceResult Result = Catalog.Get(Entry.FileTag, Entry.VersionTag);
			if (!Result.IsSuccess() || Result.GetCase() == nullptr)
			{
				OutError = FString::Printf(TEXT("Missing AngelscriptTestCode entry %s::%s"), Entry.FileTag, Entry.VersionTag);
				return false;
			}
			const AngelscriptTest::FAngelscriptTestSource Source = Result.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();
			FAngelscriptInMemorySource MemSource;
			MemSource.VirtualPath = Entry.VirtualFilename;
			MemSource.SourceBytes.Append(Bytes.GetData(), Bytes.Num());
			OutSources.Add(MoveTemp(MemSource));
			OutCaseIds.Add(Entry.CaseId);
		}
		return true;
	}

	inline bool BuildCuratedInMemorySources(
		TArray<FAngelscriptInMemorySource>& OutSources,
		TArray<FString>& OutCaseIds,
		FString& OutError)
	{
		return BuildEntriesInMemorySources(GetCuratedEntries(), OutSources, OutCaseIds, OutError);
	}

	inline bool BuildPerformanceInMemorySources(
		TArray<FAngelscriptInMemorySource>& OutSources,
		TArray<FString>& OutCaseIds,
		FString& OutError)
	{
		OutSources.Reset();
		OutCaseIds.Reset();
		TArray<FDynamicPerformanceEntry> Entries;
		if (!DiscoverPerformanceEntries(Entries, OutError))
		{
			return false;
		}
		for (FDynamicPerformanceEntry& Entry : Entries)
		{
			FAngelscriptInMemorySource MemSource;
			MemSource.VirtualPath = Entry.VirtualFilename;
			MemSource.SourceBytes = MoveTemp(Entry.SourceBytes);
			OutSources.Add(MoveTemp(MemSource));
			OutCaseIds.Add(MoveTemp(Entry.CaseId));
		}
		return true;
	}

	inline bool BuildSuiteInMemorySources(
		const EJITCorpusProfile Profile,
		const TSet<FString>& QuarantinedAutoFilenames,
		TArray<FAngelscriptInMemorySource>& OutSources,
		TArray<FString>& OutCaseIds,
		FString& OutError,
		const int32 MaxAutoCases = MAX_int32)
	{
		if (!BuildCuratedInMemorySources(OutSources, OutCaseIds, OutError))
		{
			return false;
		}

		TArray<FAutoCorpusEntry> Candidates;
		TArray<FSkippedCorpusEntry> Skipped;
		DiscoverAutoCorpusCandidates(Profile, Candidates, Skipped, MaxAutoCases);
		for (FAutoCorpusEntry& Entry : Candidates)
		{
			if (QuarantinedAutoFilenames.Contains(Entry.VirtualFilename))
			{
				continue;
			}
			FAngelscriptInMemorySource MemSource;
			MemSource.VirtualPath = Entry.VirtualFilename;
			MemSource.SourceBytes = MoveTemp(Entry.SourceBytes);
			OutSources.Add(MoveTemp(MemSource));
			OutCaseIds.Add(Entry.CaseId);
		}
		return true;
	}

	inline bool LoadPinnedCorpusEntries(
		const FString& PinnedPath,
		TArray<FAutoCorpusEntry>& OutEntries,
		FString& OutError)
	{
		OutEntries.Reset();
		FString JsonText;
		if (!FFileHelper::LoadFileToString(JsonText, *PinnedPath))
		{
			OutError = FString::Printf(TEXT("Failed to read pinned JIT corpus manifest: %s"), *PinnedPath);
			return false;
		}
		TSharedPtr<FJsonObject> Root;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
		if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
		{
			OutError = FString::Printf(TEXT("Failed to parse pinned JIT corpus JSON: %s"), *PinnedPath);
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* EntriesArr = nullptr;
		if (!Root->TryGetArrayField(TEXT("entries"), EntriesArr) || EntriesArr == nullptr)
		{
			OutError = FString::Printf(TEXT("Pinned JIT corpus missing 'entries' array: %s"), *PinnedPath);
			return false;
		}

		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}

		TSet<FString> SeenModBases;
		OutEntries.Reserve(EntriesArr->Num());
		for (const TSharedPtr<FJsonValue>& Val : *EntriesArr)
		{
			const TSharedPtr<FJsonObject>* ObjPtr = nullptr;
			if (!Val.IsValid() || !Val->TryGetObject(ObjPtr) || ObjPtr == nullptr || !ObjPtr->IsValid())
			{
				continue;
			}
			FString Domain, FileTag, VersionTag;
			if (!(*ObjPtr)->TryGetStringField(TEXT("domain"), Domain)
				|| !(*ObjPtr)->TryGetStringField(TEXT("fileTag"), FileTag)
				|| !(*ObjPtr)->TryGetStringField(TEXT("versionTag"), VersionTag))
			{
				continue;
			}
			const AngelscriptTest::FAngelscriptTestSourceResult Result = Catalog.Get(FileTag, VersionTag);
			if (!Result.IsSuccess() || Result.GetCase() == nullptr)
			{
				OutError = FString::Printf(TEXT("Pinned JIT corpus entry missing from AngelscriptTestCode: %s::%s"), *FileTag, *VersionTag);
				return false;
			}
			const AngelscriptTest::FAngelscriptTestSource Source = Result.GetCase()->GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();

			const FString IdentityKey = FileTag + TEXT("::") + VersionTag;
			const uint32 KeyHash = FCrc::StrCrc32(*IdentityKey);
			FString ModBase = FString::Printf(TEXT("JITPinned_%s_%08X"), *Domain, KeyHash);
			int32 CollisionSuffix = 1;
			while (SeenModBases.Contains(ModBase))
			{
				ModBase = FString::Printf(TEXT("JITPinned_%s_%08X_%d"), *Domain, KeyHash, CollisionSuffix++);
			}
			SeenModBases.Add(ModBase);

			FAutoCorpusEntry Entry;
			Entry.Domain = Domain;
			Entry.FileTag = FileTag;
			Entry.VersionTag = VersionTag;
			Entry.VirtualFilename = ModBase + TEXT(".as");
			Entry.CaseId = FString::Printf(TEXT("Pinned_%s_%08X_%s"), *Domain, KeyHash, *SanitizeIdentifier(FileTag + TEXT("_") + VersionTag));

			const FString OpenNs = FString::Printf(TEXT("namespace %s\n{\n"), *ModBase);
			const FString CloseNs = TEXT("\n}\n");
			FTCHARToUTF8 OpenUtf8(*OpenNs);
			FTCHARToUTF8 CloseUtf8(*CloseNs);
			Entry.SourceBytes.Reserve(OpenUtf8.Length() + Bytes.Num() + CloseUtf8.Length());
			Entry.SourceBytes.Append(reinterpret_cast<const uint8*>(OpenUtf8.Get()), OpenUtf8.Length());
			Entry.SourceBytes.Append(Bytes.GetData(), Bytes.Num());
			Entry.SourceBytes.Append(reinterpret_cast<const uint8*>(CloseUtf8.Get()), CloseUtf8.Length());
			OutEntries.Add(MoveTemp(Entry));
		}
		return !OutEntries.IsEmpty();
	}

	inline bool SavePinnedCorpusEntries(
		const FString& PinnedPath,
		TConstArrayView<FAutoCorpusEntry> Entries,
		FString& OutError)
	{
		TArray<const FAutoCorpusEntry*> Sorted;
		Sorted.Reserve(Entries.Num());
		for (const FAutoCorpusEntry& E : Entries)
		{
			Sorted.Add(&E);
		}
		Sorted.Sort([](const FAutoCorpusEntry& A, const FAutoCorpusEntry& B)
		{
			if (A.Domain != B.Domain) return A.Domain < B.Domain;
			if (A.FileTag != B.FileTag) return A.FileTag < B.FileTag;
			return A.VersionTag < B.VersionTag;
		});

		FString Json;
		Json.Reserve(Sorted.Num() * 110 + 128);
		Json += TEXT("{\n\t\"version\": 1,\n\t\"entries\": [\n");
		for (int32 i = 0; i < Sorted.Num(); ++i)
		{
			const FAutoCorpusEntry* E = Sorted[i];
			Json += FString::Printf(
				TEXT("\t\t{ \"domain\": \"%s\", \"fileTag\": \"%s\", \"versionTag\": \"%s\" }%s\n"),
				*E->Domain, *E->FileTag, *E->VersionTag, (i + 1 < Sorted.Num()) ? TEXT(",") : TEXT(""));
		}
		Json += TEXT("\t]\n}\n");
		if (!FFileHelper::SaveStringToFile(Json, *PinnedPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			OutError = FString::Printf(TEXT("Failed to save pinned JIT corpus manifest: %s"), *PinnedPath);
			return false;
		}
		return true;
	}

	inline bool BuildSuiteInMemorySourcesFromManifest(
		const FString& ManifestPath,
		TArray<FAngelscriptInMemorySource>& OutSources,
		TArray<FString>& OutCaseIds,
		FString& OutError)
	{
		EJITCorpusProfile Profile = GetActiveCorpusProfile();
		TSet<FString> Quarantined;

		FString ManifestText;
		if (FFileHelper::LoadFileToString(ManifestText, *ManifestPath))
		{
			TSharedPtr<FJsonObject> Root;
			const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ManifestText);
			if (FJsonSerializer::Deserialize(Reader, Root) && Root.IsValid())
			{
				bool bUsePinnedCorpus = false;
				if (Root->TryGetBoolField(TEXT("usePinnedCorpus"), bUsePinnedCorpus) && bUsePinnedCorpus)
				{
					if (!BuildCuratedInMemorySources(OutSources, OutCaseIds, OutError))
					{
						return false;
					}
					FString PinnedPath = FPaths::ConvertRelativePathToFull(
						FPaths::GetPath(ManifestPath) / TEXT("../../AngelscriptJITGenTests/StaticJITTestCase.json"));
					FPaths::NormalizeFilename(PinnedPath);
					TArray<FAutoCorpusEntry> Pinned;
					if (!LoadPinnedCorpusEntries(PinnedPath, Pinned, OutError))
					{
						return false;
					}
					OutSources.Reserve(OutSources.Num() + Pinned.Num());
					for (FAutoCorpusEntry& Entry : Pinned)
					{
						FAngelscriptInMemorySource MemSource;
						MemSource.VirtualPath = Entry.VirtualFilename;
						MemSource.SourceBytes = MoveTemp(Entry.SourceBytes);
						OutSources.Add(MoveTemp(MemSource));
						OutCaseIds.Add(Entry.CaseId);
					}
					return true;
				}
				FString ProfileStr;
				if (Root->TryGetStringField(TEXT("corpusProfile"), ProfileStr)
					&& ProfileStr.Equals(TEXT("Full"), ESearchCase::IgnoreCase))
				{
					Profile = EJITCorpusProfile::Full;
				}
				const TArray<TSharedPtr<FJsonValue>>* QuarantinedArr = nullptr;
				if (Root->TryGetArrayField(TEXT("quarantinedAutoFiles"), QuarantinedArr) && QuarantinedArr != nullptr)
				{
					for (const TSharedPtr<FJsonValue>& Val : *QuarantinedArr)
					{
						FString Name;
						if (Val.IsValid() && Val->TryGetString(Name) && !Name.IsEmpty())
						{
							Quarantined.Add(MoveTemp(Name));
						}
					}
					return BuildSuiteInMemorySources(Profile, Quarantined, OutSources, OutCaseIds, OutError);
				}
			}
		}

		return BuildCuratedInMemorySources(OutSources, OutCaseIds, OutError);
	}
}

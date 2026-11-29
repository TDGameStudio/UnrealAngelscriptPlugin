#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestPropRebuildGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	struct FExpectedCell
	{
		FString CaseId;
		FString EntryName;
		FString Needle;
		int32 Expected = 0;
		bool bSourceOnly = false;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-PROP-REBUILD-METADATA-REBUILD-STORED_SAME_SOURCE");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentIndexed(const TCHAR* Scenario)
	{
		return FCString::Strcmp(Scenario, TEXT("REGISTERED_INDEXED_SAME_SOURCE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("REGISTERED_INDEXED_VALUE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("REGISTERED_INDEXED_CONSTNESS")) == 0
			|| FCString::Strcmp(Scenario, TEXT("REGISTERED_INDEXED_INDEX_TYPE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("REGISTERED_INDEXED_OVERLOAD_SET")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Scenario)
	{
		if (FCString::Strcmp(Scenario, TEXT("REGISTERED_SETTER_PRESENCE")) == 0)
		{
			return 73;
		}
		const bool bChanged =
			FCString::Strcmp(Scenario, TEXT("STORED_VALUE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("STORED_FIELD_TYPE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("STORED_FIELD_ORDER")) == 0
			|| FCString::Strcmp(Scenario, TEXT("STORED_INHERITANCE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("REGISTERED_READ_VALUE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("REGISTERED_INDEXED_VALUE")) == 0;
		const int32 BaseValue = bChanged ? 29 : 11;
		return IndependentIndexed(Scenario) ? BaseValue + 1 : BaseValue;
	}

	static FString IndependentNeedle(const TCHAR* Scenario)
	{
		if (FCString::Strcmp(Scenario, TEXT("REGISTERED_SETTER_PRESENCE")) == 0)
		{
			return TEXT("Receiver.Value = 73;");
		}
		if (FCString::Strcmp(Scenario, TEXT("REGISTERED_INDEXED_INDEX_TYPE")) == 0)
		{
			return TEXT("\tuint Index = uint(1);");
		}
		if (IndependentIndexed(Scenario))
		{
			return TEXT("\tint Index = int(1);");
		}
		if (FCString::Strncmp(Scenario, TEXT("STORED_"), 7) == 0)
		{
			return TEXT("return int(Receiver.Stored);");
		}
		return TEXT("return Receiver.Value;");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kObservations[] = {
			TEXT("METADATA"), TEXT("RUNTIME"), TEXT("OLD_HANDLE_CLEANUP")};
		static const TCHAR* const kPaths[] = {TEXT("REBUILD"), TEXT("SAVE_LOAD")};
		static const TCHAR* const kScenarios[] = {
			TEXT("STORED_SAME_SOURCE"), TEXT("STORED_VALUE"), TEXT("STORED_FIELD_TYPE"),
			TEXT("STORED_FIELD_ORDER"), TEXT("STORED_INHERITANCE"), TEXT("REGISTERED_SAME_SOURCE"),
			TEXT("REGISTERED_READ_VALUE"), TEXT("REGISTERED_GETTER_PRESENCE"),
			TEXT("REGISTERED_SETTER_PRESENCE"), TEXT("REGISTERED_CONSTNESS"),
			TEXT("REGISTERED_INDEXED_SAME_SOURCE"), TEXT("REGISTERED_INDEXED_VALUE"),
			TEXT("REGISTERED_INDEXED_CONSTNESS"), TEXT("REGISTERED_INDEXED_INDEX_TYPE"),
			TEXT("REGISTERED_INDEXED_OVERLOAD_SET")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(90);
		for (int32 Index = 0; Index < 90; ++Index)
		{
			const TCHAR* const Observation = kObservations[Index / 30];
			const TCHAR* const Path = kPaths[(Index / 15) % 2];
			const TCHAR* const Scenario = kScenarios[Index % 15];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-PROP-REBUILD-%s-%s-%s"), Observation, Path, Scenario);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Expected = IndependentExpected(Scenario);
			Cell.Needle = IndependentNeedle(Scenario);
			Cell.bSourceOnly = FCString::Strcmp(Observation, TEXT("RUNTIME")) != 0;
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.PropRebuildGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][PropRebuildGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EPropRebuildObservation;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FPropRebuildGenerator;
	using AngelscriptTest::Generate::FPropRebuildParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FPropRebuildGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-PROP-REBUILD"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangPropRebuildMetadataRebuildStoredSameSource"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("PropRebuildGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("PropRebuildGenerator dump path=%s cases=90 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (90));
	REQUIRE((Cases.Num()) == (90));

	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		CHECK(Cases[Index].bLimitedObservation);
		CHECK(Cases[Index].Execution == (Expected.bSourceOnly
			? EGeneratedCaseExecution::SourceOnly
			: EGeneratedCaseExecution::Standalone));
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("Second-version")));
	}

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangPropRebuildMetadataRebuildStoredSameSource()")));

	FPropRebuildParams DefaultParams;
	CHECK(Generator.BuildScenarioSource(DefaultParams).Contains(TEXT("int Entry()")));
	FPropRebuildParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildScenarioSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/PropRebuildGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FPropRebuildParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildScenarioSource(InvalidName).IsEmpty());
	FPropRebuildParams InvalidEnum = DefaultParams;
	InvalidEnum.Observation = static_cast<EPropRebuildObservation>(3);
	CHECK(Generator.BuildScenarioSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Expected));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-PROP-REBUILD-"))) == (90));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (0));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/PropRebuildGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("PropRebuildGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

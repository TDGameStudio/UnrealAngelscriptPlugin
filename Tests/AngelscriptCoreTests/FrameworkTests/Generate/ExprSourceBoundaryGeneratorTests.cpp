#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestExprSourceBoundaryGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ExprSourceBoundaryGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-EXPR-SOURCE-BOUNDARY-FIRST-INITIALIZER-PARENTHESES_ONE");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static const TCHAR* BuildToken(const int32 Build)
{
	static const TCHAR* const kTokens[] = {TEXT("FIRST"), TEXT("SAME_REBUILD"), TEXT("CHANGED_REBUILD")};
	return kTokens[Build];
}

static const TCHAR* ContextToken(const int32 Context)
{
	static const TCHAR* const kTokens[] = {
		TEXT("INITIALIZER"), TEXT("ARGUMENT"), TEXT("RETURN"), TEXT("CONDITION"), TEXT("INDEX")};
	return kTokens[Context];
}

static const TCHAR* ScenarioToken(const int32 Scenario)
{
	static const TCHAR* const kTokens[] = {
		TEXT("PARENTHESES_ONE"), TEXT("PARENTHESES_EIGHT"), TEXT("PARENTHESES_SIXTY_FOUR"),
		TEXT("CHAIN_ONE"), TEXT("CHAIN_EIGHT"), TEXT("CHAIN_THIRTY_TWO"),
		TEXT("ARGUMENTS_ZERO"), TEXT("ARGUMENTS_ONE"), TEXT("ARGUMENTS_MANY"),
		TEXT("NUMERIC_MINIMUM"), TEXT("NUMERIC_MAXIMUM"), TEXT("WHITESPACE"),
		TEXT("COMMENTS"), TEXT("MULTILINE")};
	return kTokens[Scenario];
}

static int32 IndependentSeed(const int32 Build)
{
	return Build == 2 ? 58 : 41;
}

static int32 IndependentExpected(const int32 Build, const int32 Scenario)
{
	const int32 Seed = IndependentSeed(Build);
	if (Scenario == 3)
	{
		return Seed + 1;
	}
	if (Scenario == 4)
	{
		return Seed + 8;
	}
	if (Scenario == 5)
	{
		return Seed + 32;
	}
	if (Scenario == 8)
	{
		return Seed + 120;
	}
	if (Scenario == 9)
	{
		return Build == 2 ? MIN_int32 + 17 : MIN_int32;
	}
	if (Scenario == 10)
	{
		return Build == 2 ? MAX_int32 - 17 : MAX_int32;
	}
	if (Scenario >= 11)
	{
		return Seed + 3;
	}
	return Seed;
}

static FString IndependentNeedle(const int32 Build, const int32 Scenario)
{
	const int32 Seed = IndependentSeed(Build);
	if (Scenario == 0)
	{
		return FString::Printf(TEXT("(int64(%d))"), Seed);
	}
	if (Scenario == 1)
	{
		return TEXT("((((((((");
	}
	if (Scenario == 2)
	{
		return TEXT("int64(");
	}
	if (Scenario == 3)
	{
		return FString::Printf(TEXT("MakeBoundaryChain(%d).Step().Value"), Seed);
	}
	if (Scenario == 6)
	{
		return Build == 2 ? TEXT("BoundaryArgumentsZeroChanged()") : TEXT("BoundaryArgumentsZero()");
	}
	if (Scenario == 7)
	{
		return FString::Printf(TEXT("BoundaryArgumentsOne(%d)"), Seed);
	}
	if (Scenario == 8)
	{
		return FString::Printf(TEXT("BoundaryArgumentsMany(%d"), Seed);
	}
	if (Scenario == 9)
	{
		return Build == 2 ? TEXT("int64(-2147483647 - 1) + 17") : TEXT("int64(-2147483647 - 1)");
	}
	if (Scenario == 10)
	{
		return Build == 2 ? TEXT("int64(2147483647) - 17") : TEXT("int64(2147483647)");
	}
	if (Scenario == 11)
	{
		return FString::Printf(TEXT("int64(  %d\t+\t3  )"), Seed);
	}
	if (Scenario == 12)
	{
		return FString::Printf(TEXT("int64(%d /* seed */ + /* delta */ 3)"), Seed);
	}
	if (Scenario == 13)
	{
		return FString::Printf(TEXT("%d"), Seed);
	}
	return FString::Printf(TEXT("MakeBoundaryChain(%d)"), Seed);
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	TArray<FExpectedCell> Cells;
	Cells.SetNum(210);
	for (int32 Index = 0; Index < 210; ++Index)
	{
		const int32 Build = Index / 70;
		const int32 Context = (Index / 14) % 5;
		const int32 Scenario = Index % 14;
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-EXPR-SOURCE-BOUNDARY-%s-%s-%s"),
			BuildToken(Build),
			ContextToken(Context),
			ScenarioToken(Scenario));
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = IndependentNeedle(Build, Scenario);
		Cell.Expected = IndependentExpected(Build, Scenario);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ExprSourceBoundaryGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ExprSourceBoundaryGenerator]")
{
	using namespace ExprSourceBoundaryGeneratorTestHelpers;

	using AngelscriptTest::Generate::EExprSourceBoundaryBuild;
	using AngelscriptTest::Generate::EExprSourceBoundaryContext;
	using AngelscriptTest::Generate::EExprSourceBoundaryScenario;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::FExprSourceBoundaryGenerator;
	using AngelscriptTest::Generate::FExprSourceBoundaryParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FExprSourceBoundaryGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-EXPR-SOURCE-BOUNDARY")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangExprSourceBoundaryFirstInitializerParenthesesOne")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ExprSourceBoundaryGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ExprSourceBoundaryGenerator dump path=%s cases=210 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 210);
	REQUIRE(Cases.Num() == 210);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ExprSourceBoundaryGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
		CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
		CHECK(Cases[Index].bLimitedObservation);
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
		CHECK(CaseSource.Contains(Expected.Needle));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
		if (Expected.CaseId.Contains(TEXT("SAME_REBUILD")) || Expected.CaseId.Contains(TEXT("CHANGED_REBUILD")))
		{
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
		}
	}
	CHECK(CountOccurrences(Aggregate, TEXT("struct FBoundaryChain")) == 1);

	FExprSourceBoundaryParams DefaultParams;
	CHECK(Generator.BuildExpressionBoundarySource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildExpressionBoundarySource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildExpressionBoundarySource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Build = static_cast<EExprSourceBoundaryBuild>(3);
	CHECK(Generator.BuildExpressionBoundarySource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-EXPR-SOURCE-BOUNDARY-")) == 210);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ExprSourceBoundaryGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ExprSourceBoundaryGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

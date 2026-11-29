#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestExprEvalOrderGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ExprEvalOrderGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bFault = false;
};

static constexpr const TCHAR* ProbeCaseId =
	TEXT("LANG-EXPR-EVAL-ORDER-BINARY-TWO-COMPLETE-SINGLE_LINE");
static constexpr const TCHAR* ForeignCaseId =
	TEXT("LANG-EXPR-LAZY-EVALUATION-LOGICAL_AND-VALUE-FALSE-SINGLE_LINE");

static int32 IndependentCount(const TCHAR* Count)
{
	if (FCString::Strcmp(Count, TEXT("TWO")) == 0)
	{
		return 2;
	}
	if (FCString::Strcmp(Count, TEXT("THREE")) == 0)
	{
		return 3;
	}
	return 8;
}

static int32 IndependentExpected(const TCHAR* Composition, const TCHAR* Count)
{
	const int32 N = IndependentCount(Count);
	const int32 Sum = N * (N + 1) / 2;
	return FCString::Strcmp(Composition, TEXT("COMPOUND_ASSIGNMENT")) == 0 ? 10 + Sum : Sum;
}

static FString IndependentNeedle(const TCHAR* Composition, const TCHAR* Outcome, const TCHAR* Shape)
{
	if (FCString::Strcmp(Outcome, TEXT("EXCEPTION_MIDDLE")) == 0
		&& FCString::Strcmp(Shape, TEXT("SINGLE_LINE")) == 0)
	{
		return TEXT("RecordEagerStage");
	}
	if (FCString::Strcmp(Shape, TEXT("COMMENTS")) == 0)
	{
		return TEXT("/* stage_1 */");
	}
	if (FCString::Strcmp(Shape, TEXT("NESTED_PARENTHESES")) == 0)
	{
		return TEXT("(((");
	}
	if (FCString::Strcmp(Composition, TEXT("ASSIGNMENT")) == 0)
	{
		return TEXT("Target");
	}
	if (FCString::Strcmp(Composition, TEXT("COMPOUND_ASSIGNMENT")) == 0)
	{
		return TEXT("+=");
	}
	if (FCString::Strcmp(Composition, TEXT("CALL_ARGUMENTS")) == 0)
	{
		return TEXT("CollectEager(");
	}
	if (FCString::Strcmp(Composition, TEXT("CONSTRUCTOR_ARGUMENTS")) == 0)
	{
		return TEXT("FEagerConstructed");
	}
	if (FCString::Strcmp(Composition, TEXT("INDEX_ARGUMENTS")) == 0)
	{
		return TEXT("Indexer[");
	}
	if (FCString::Strcmp(Composition, TEXT("CALL_CHAIN")) == 0)
	{
		return TEXT(".Step(");
	}
	if (FCString::Strcmp(Composition, TEXT("MEMBER_INDEX_CHAIN")) == 0)
	{
		return TEXT("[0]");
	}
	if (FCString::Strcmp(Composition, TEXT("NESTED_CAST")) == 0)
	{
		return TEXT("double(");
	}
	return TEXT("RecordEagerStage(1, 1, ");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kCompositions[] = {
		TEXT("BINARY"), TEXT("ASSIGNMENT"), TEXT("COMPOUND_ASSIGNMENT"), TEXT("CALL_ARGUMENTS"),
		TEXT("CONSTRUCTOR_ARGUMENTS"), TEXT("INDEX_ARGUMENTS"), TEXT("CALL_CHAIN"),
		TEXT("MEMBER_INDEX_CHAIN"), TEXT("NESTED_CAST")};
	static const TCHAR* const kCounts[] = {TEXT("TWO"), TEXT("THREE"), TEXT("EIGHT")};
	static const TCHAR* const kOutcomes[] = {
		TEXT("COMPLETE"), TEXT("EXCEPTION_FIRST"), TEXT("EXCEPTION_MIDDLE"), TEXT("EXCEPTION_LAST")};
	static const TCHAR* const kShapes[] = {
		TEXT("SINGLE_LINE"), TEXT("WHITESPACE"), TEXT("COMMENTS"), TEXT("MULTILINE"),
		TEXT("NESTED_PARENTHESES")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(540);
	for (int32 Index = 0; Index < 540; ++Index)
	{
		const TCHAR* const Composition = kCompositions[Index / 60];
		const TCHAR* const Count = kCounts[(Index / 20) % 3];
		const TCHAR* const Outcome = kOutcomes[(Index / 5) % 4];
		const TCHAR* const Shape = kShapes[Index % 5];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-EXPR-EVAL-ORDER-%s-%s-%s-%s"), Composition, Count, Outcome, Shape);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bFault = FCString::Strcmp(Outcome, TEXT("COMPLETE")) != 0;
		Cell.Expected = Cell.bFault ? 0 : IndependentExpected(Composition, Count);
		Cell.Needle = IndependentNeedle(Composition, Outcome, Shape);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ExprEvalOrderGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ExprEvalOrderGenerator]")
{
	using namespace ExprEvalOrderGeneratorTestHelpers;

	using AngelscriptTest::Generate::EExprEvalOrderComposition;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FExprEvalOrderGenerator;
	using AngelscriptTest::Generate::FExprEvalOrderParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FExprEvalOrderGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-EXPR-EVAL-ORDER")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangExprEvalOrderBinaryTwoCompleteSingleLine")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ExprEvalOrderGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ExprEvalOrderGenerator dump path=%s cases=540 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 540);
	REQUIRE(Cases.Num() == 540);
	REQUIRE(ExpectedCells.Num() == 540);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ExprEvalOrderGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 FaultCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK(Cases[Index].ExpectedException == FString(TEXT("Divide by zero")));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
		}
		else
		{
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
		}
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}
	CHECK(FaultCount == 405);
	CHECK(CountOccurrences(Aggregate, TEXT("int RecordEagerStage(")) == 1);
	CHECK(CountOccurrences(Aggregate, TEXT("struct FEagerChain")) == 1);

	CHECK(Generator.BuildCaseSource(ProbeCaseId) == Generator.BuildCaseSource(ProbeCaseId));
	FExprEvalOrderParams DefaultParams;
	CHECK(Generator.BuildEagerEvaluationSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildEagerEvaluationSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildEagerEvaluationSource(DefaultParams).IsEmpty());
	FExprEvalOrderParams InvalidEnum;
	InvalidEnum.Composition = static_cast<EExprEvalOrderComposition>(9);
	CHECK(Generator.BuildEagerEvaluationSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == ExpectedCells[0].Expected);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-EXPR-EVAL-ORDER-")) == 540);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ExprEvalOrderGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ExprEvalOrderGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

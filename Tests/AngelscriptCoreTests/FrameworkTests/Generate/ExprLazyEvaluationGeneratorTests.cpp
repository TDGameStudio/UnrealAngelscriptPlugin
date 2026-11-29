#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestExprLazyEvaluationGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ExprLazyEvaluationGeneratorTestHelpers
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
	TEXT("LANG-EXPR-LAZY-EVALUATION-LOGICAL_AND-VALUE-FALSE-SINGLE_LINE");
static constexpr const TCHAR* ZeroCaseId =
	TEXT("LANG-EXPR-LAZY-EVALUATION-LOGICAL_AND-VALUE-FALSE-SINGLE_LINE");
static constexpr const TCHAR* ForeignCaseId =
	TEXT("LANG-EXPR-ASSOCIATIVITY-UNPARENTHESIZED-MULTIPLICATIVE-REPEATED_OPERATOR");

static bool IndependentGuardedSelected(const TCHAR* Form, const TCHAR* Selector)
{
	const bool bTrue = FCString::Strcmp(Selector, TEXT("TRUE")) == 0;
	if (FCString::Strcmp(Form, TEXT("LOGICAL_AND")) == 0)
	{
		return bTrue;
	}
	if (FCString::Strcmp(Form, TEXT("LOGICAL_OR")) == 0)
	{
		return !bTrue;
	}
	return bTrue;
}

static int32 IndependentExpected(const TCHAR* Form, const TCHAR* Selector)
{
	const bool bTrue = FCString::Strcmp(Selector, TEXT("TRUE")) == 0;
	if (FCString::Strcmp(Form, TEXT("LOGICAL_AND")) == 0)
	{
		return bTrue ? 1 : 0;
	}
	if (FCString::Strcmp(Form, TEXT("LOGICAL_OR")) == 0)
	{
		return 1;
	}
	return bTrue ? 41 : 23;
}

static FString IndependentNeedle(const TCHAR* Form, const TCHAR* Outcome, const TCHAR* Shape)
{
	if (FCString::Strcmp(Shape, TEXT("MULTILINE")) == 0)
	{
		return FCString::Strcmp(Form, TEXT("LOGICAL_OR")) == 0 ? TEXT("\t\t||") : (
			FCString::Strcmp(Form, TEXT("LOGICAL_AND")) == 0 ? TEXT("\t\t&&") : TEXT("\t\t?"));
	}
	if (FCString::Strcmp(Outcome, TEXT("EXCEPTION")) == 0)
	{
		return FCString::Strcmp(Form, TEXT("CONDITIONAL")) == 0
			? TEXT("RaiseGuardedInt()")
			: TEXT("RaiseGuardedBool()");
	}
	if (FCString::Strcmp(Outcome, TEXT("SIDE_EFFECT")) == 0)
	{
		return FCString::Strcmp(Form, TEXT("CONDITIONAL")) == 0
			? TEXT("RecordExpressionInt(2, 41)")
			: TEXT("RecordExpressionBool(2, true)");
	}
	if (FCString::Strcmp(Shape, TEXT("COMMENTS")) == 0)
	{
		return TEXT("/* selector */");
	}
	if (FCString::Strcmp(Shape, TEXT("PARENTHESIZED")) == 0)
	{
		return FCString::Strcmp(Form, TEXT("CONDITIONAL")) == 0 ? TEXT(") ? (") : TEXT("((");
	}
	if (FCString::Strcmp(Form, TEXT("LOGICAL_AND")) == 0)
	{
		return TEXT(" && ");
	}
	if (FCString::Strcmp(Form, TEXT("LOGICAL_OR")) == 0)
	{
		return TEXT(" || ");
	}
	return TEXT("RecordExpressionInt(3, 23)");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kForms[] = {TEXT("LOGICAL_AND"), TEXT("LOGICAL_OR"), TEXT("CONDITIONAL")};
	static const TCHAR* const kOutcomes[] = {TEXT("VALUE"), TEXT("SIDE_EFFECT"), TEXT("EXCEPTION")};
	static const TCHAR* const kSelectors[] = {TEXT("FALSE"), TEXT("TRUE")};
	static const TCHAR* const kShapes[] = {
		TEXT("SINGLE_LINE"), TEXT("COMMENTS"), TEXT("MULTILINE"), TEXT("PARENTHESIZED")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(72);
	for (int32 Index = 0; Index < 72; ++Index)
	{
		const TCHAR* const Form = kForms[Index / 24];
		const TCHAR* const Outcome = kOutcomes[(Index / 8) % 3];
		const TCHAR* const Selector = kSelectors[(Index / 4) % 2];
		const TCHAR* const Shape = kShapes[Index % 4];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-EXPR-LAZY-EVALUATION-%s-%s-%s-%s"), Form, Outcome, Selector, Shape);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bFault = FCString::Strcmp(Outcome, TEXT("EXCEPTION")) == 0
			&& IndependentGuardedSelected(Form, Selector);
		Cell.Expected = Cell.bFault ? 0 : IndependentExpected(Form, Selector);
		Cell.Needle = IndependentNeedle(Form, Outcome, Shape);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ExprLazyEvaluationGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ExprLazyEvaluationGenerator]")
{
	using namespace ExprLazyEvaluationGeneratorTestHelpers;

	using AngelscriptTest::Generate::EExprLazyForm;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FExprLazyEvaluationGenerator;
	using AngelscriptTest::Generate::FExprLazyEvaluationParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FExprLazyEvaluationGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-EXPR-LAZY-EVALUATION")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangExprLazyEvaluationLogicalAndValueFalseSingleLine")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ExprLazyEvaluationGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ExprLazyEvaluationGenerator dump path=%s cases=72 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 72);
	REQUIRE(Cases.Num() == 72);
	REQUIRE(ExpectedCells.Num() == 72);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ExprLazyEvaluationGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 FaultCount = 0;
	int32 ZeroCount = 0;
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
			if (Expected.Expected == 0)
			{
				++ZeroCount;
			}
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
	CHECK(FaultCount == 12);
	CHECK(ZeroCount > 0);

	CHECK(Generator.BuildCaseSource(ProbeCaseId) == Generator.BuildCaseSource(ProbeCaseId));
	CHECK(Aggregate.Contains(TEXT("int EntryLangExprLazyEvaluationLogicalAndValueFalseSingleLine()")));
	CHECK(CountOccurrences(Aggregate, TEXT("bool RaiseGuardedBool()")) == 1);
	CHECK(CountOccurrences(Aggregate, TEXT("int RaiseGuardedInt()")) == 1);

	FExprLazyEvaluationParams DefaultParams;
	CHECK(Generator.BuildLazyEvaluationSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildLazyEvaluationSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildLazyEvaluationSource(DefaultParams).IsEmpty());
	FExprLazyEvaluationParams InvalidEnum;
	InvalidEnum.Form = static_cast<EExprLazyForm>(3);
	CHECK(Generator.BuildLazyEvaluationSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);
	CHECK(Generator.GetExpected(ZeroCaseId) == 0);

	bool bFoundZeroCase = false;
	for (int32 Index = 0; Index < Cases.Num(); ++Index)
	{
		if (Cases[Index].CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == 0);
		}
	}
	CHECK(bFoundZeroCase);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-EXPR-LAZY-EVALUATION-")) == 72);
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		FString DumpBody;
		CHECK(ExtractFunction(Dump, ExpectedCells[Index].EntryName, DumpBody));
		FString AggregateBody;
		CHECK(ExtractFunction(Aggregate, ExpectedCells[Index].EntryName, AggregateBody));
		CHECK(DumpBody == AggregateBody);
	}
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ExprLazyEvaluationGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ExprLazyEvaluationGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

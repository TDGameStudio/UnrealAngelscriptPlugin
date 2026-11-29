#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestExprFailureGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ExprFailureGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	bool bReject = false;
	FString ExceptionText;
};

static constexpr const TCHAR* ProbeCaseId =
	TEXT("LANG-EXPR-FAILURE-INITIALIZER-DIVIDE_ZERO-FRESH_MODULE");
static constexpr const TCHAR* ForeignCaseId =
	TEXT("LANG-EXPR-CHAIN-INITIALIZER-TWO-CALL_MEMBER-VALID");

static bool IndependentReject(const TCHAR* Failure)
{
	return FCString::Strcmp(Failure, TEXT("INVALID_LVALUE")) == 0
		|| FCString::Strcmp(Failure, TEXT("MISSING_DELIMITER")) == 0
		|| FCString::Strcmp(Failure, TEXT("MALFORMED_TERNARY")) == 0
		|| FCString::Strcmp(Failure, TEXT("MISSING_SYMBOL")) == 0
		|| FCString::Strcmp(Failure, TEXT("AMBIGUOUS_SYMBOL")) == 0
		|| FCString::Strcmp(Failure, TEXT("INACCESSIBLE_MEMBER")) == 0
		|| FCString::Strcmp(Failure, TEXT("MISSING_MEMBER")) == 0;
}

static FString IndependentException(const TCHAR* Failure)
{
	if (FCString::Strcmp(Failure, TEXT("DIVIDE_ZERO")) == 0)
	{
		return TEXT("Divide by zero");
	}
	if (FCString::Strcmp(Failure, TEXT("INDEX_OUT_OF_RANGE")) == 0)
	{
		return TEXT("Expression index out of range");
	}
	if (FCString::Strcmp(Failure, TEXT("NULL_ACCESS")) == 0)
	{
		return TEXT("Null pointer access");
	}
	if (FCString::Strcmp(Failure, TEXT("EXCEPTION_LEFT")) == 0)
	{
		return TEXT("Expression left operand exception");
	}
	if (FCString::Strcmp(Failure, TEXT("EXCEPTION_RIGHT")) == 0)
	{
		return TEXT("Expression right operand exception");
	}
	return FString();
}

static FString IndependentNeedle(const TCHAR* Context, const TCHAR* Failure)
{
	if (FCString::Strcmp(Context, TEXT("RETURN")) == 0)
	{
		return TEXT("ProduceFailure_");
	}
	if (FCString::Strcmp(Failure, TEXT("INVALID_LVALUE")) == 0)
	{
		return TEXT("((1 + 2) = 3)");
	}
	if (FCString::Strcmp(Failure, TEXT("MISSING_DELIMITER")) == 0)
	{
		return TEXT("RecordFailureStage(1]");
	}
	if (FCString::Strcmp(Failure, TEXT("MALFORMED_TERNARY")) == 0)
	{
		return TEXT("(true ? RecordFailureStage(1))");
	}
	if (FCString::Strcmp(Failure, TEXT("MISSING_SYMBOL")) == 0)
	{
		return TEXT("MissingFailureSymbol");
	}
	if (FCString::Strcmp(Failure, TEXT("AMBIGUOUS_SYMBOL")) == 0)
	{
		return TEXT("ResolveAmbiguousFailure(nullptr)");
	}
	if (FCString::Strcmp(Failure, TEXT("INACCESSIBLE_MEMBER")) == 0)
	{
		return TEXT("HiddenOwner.HiddenFailureMember");
	}
	if (FCString::Strcmp(Failure, TEXT("MISSING_MEMBER")) == 0)
	{
		return TEXT("MissingOwner.MissingFailureMember");
	}
	if (FCString::Strcmp(Failure, TEXT("DIVIDE_ZERO")) == 0)
	{
		return TEXT("RecordFailureStage(1) / RecordFailureStage(0)");
	}
	if (FCString::Strcmp(Failure, TEXT("INDEX_OUT_OF_RANGE")) == 0)
	{
		return TEXT("FailureIndex[RecordFailureStage(9)]");
	}
	if (FCString::Strcmp(Failure, TEXT("NULL_ACCESS")) == 0)
	{
		return TEXT("NullFailure.GetValue()");
	}
	if (FCString::Strcmp(Failure, TEXT("EXCEPTION_LEFT")) == 0)
	{
		return TEXT("ThrowFailureStage(1)");
	}
	if (FCString::Strcmp(Failure, TEXT("EXCEPTION_RIGHT")) == 0)
	{
		return TEXT("ThrowFailureStage(2)");
	}
	if (FCString::Strcmp(Context, TEXT("LOOP_CLAUSE")) == 0)
	{
		return TEXT("for (;");
	}
	return TEXT("RecordFailureStage");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kContexts[] = {
		TEXT("INITIALIZER"), TEXT("ASSIGNMENT"), TEXT("ARGUMENT"), TEXT("RETURN"),
		TEXT("CONDITION"), TEXT("LOOP_CLAUSE"), TEXT("SWITCH_SELECTOR"), TEXT("INDEX")};
	static const TCHAR* const kFailures[] = {
		TEXT("INVALID_LVALUE"), TEXT("MISSING_DELIMITER"), TEXT("MALFORMED_TERNARY"),
		TEXT("MISSING_SYMBOL"), TEXT("AMBIGUOUS_SYMBOL"), TEXT("INACCESSIBLE_MEMBER"),
		TEXT("MISSING_MEMBER"), TEXT("DIVIDE_ZERO"), TEXT("INDEX_OUT_OF_RANGE"),
		TEXT("NULL_ACCESS"), TEXT("EXCEPTION_LEFT"), TEXT("EXCEPTION_RIGHT")};
	static const TCHAR* const kRecoveries[] = {TEXT("FRESH_MODULE"), TEXT("REBUILD_OR_CONTEXT_REUSE")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(192);
	for (int32 Index = 0; Index < 192; ++Index)
	{
		const TCHAR* const Context = kContexts[Index / 24];
		const TCHAR* const Failure = kFailures[(Index / 2) % 12];
		const TCHAR* const Recovery = kRecoveries[Index % 2];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-EXPR-FAILURE-%s-%s-%s"), Context, Failure, Recovery);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Failure);
		Cell.ExceptionText = IndependentException(Failure);
		Cell.Needle = IndependentNeedle(Context, Failure);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ExprFailureGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ExprFailureGenerator]")
{
	using namespace ExprFailureGeneratorTestHelpers;

	using AngelscriptTest::Generate::EExprFailureContext;
	using AngelscriptTest::Generate::EExprFailureKind;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FExprFailureGenerator;
	using AngelscriptTest::Generate::FExprFailureParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FExprFailureGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-EXPR-FAILURE")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangExprFailureInitializerDivideZeroFreshModule")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ExprFailureGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ExprFailureGenerator dump path=%s cases=192 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 80);
	REQUIRE(Cases.Num() == 192);
	REQUIRE(ExpectedCells.Num() == 192);
	CHECK(RejectIds.Num() == 112);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ExprFailureGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 FaultCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK(Cases[Index].EntryDeclaration == FString());
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
			if (Representative.Contains(Expected.EntryName))
			{
				FString GeneratedBody;
				CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
		else
		{
			++FaultCount;
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK(Cases[Index].ExpectedException == Expected.ExceptionText);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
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
	}
	CHECK(RejectCount == 112);
	CHECK(FaultCount == 80);

	const FString OwnedFault = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedFault);
	CHECK(OwnedFault.Contains(TEXT("int EntryLangExprFailureInitializerDivideZeroFreshModule()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangExprFailureInitializerDivideZeroFreshModule()")));
	CHECK(CountOccurrences(Aggregate, TEXT("int RecordFailureStage(int Marker)")) == 1);

	FExprFailureParams DefaultParams;
	CHECK(Generator.BuildExpressionFailureSource(DefaultParams).IsEmpty());
	FExprFailureParams DivideZero;
	DivideZero.Failure = EExprFailureKind::DivideZero;
	CHECK(Generator.BuildExpressionFailureSource(DivideZero).Contains(TEXT("int Entry()")));
	DivideZero.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildExpressionFailureSource(DivideZero).Contains(TEXT("int ProbeEntry()")));
	DivideZero.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildExpressionFailureSource(DivideZero).IsEmpty());
	FExprFailureParams InvalidEnum;
	InvalidEnum.Context = static_cast<EExprFailureContext>(8);
	CHECK(Generator.BuildExpressionFailureSource(InvalidEnum).IsEmpty());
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
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-EXPR-FAILURE-")) == 192);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 112);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ExprFailureGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ExprFailureGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

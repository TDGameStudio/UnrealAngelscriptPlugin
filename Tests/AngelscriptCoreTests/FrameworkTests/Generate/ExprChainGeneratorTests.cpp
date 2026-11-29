#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestExprChainGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ExprChainGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
	bool bFault = false;
	FString ExceptionText;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-EXPR-CHAIN-INITIALIZER-TWO-CALL_MEMBER-VALID");
static constexpr const TCHAR* ForeignCaseId =
	TEXT("LANG-EXPR-ASSOCIATIVITY-UNPARENTHESIZED-MULTIPLICATIVE-REPEATED_OPERATOR");

static int32 IndependentDepth(const TCHAR* Depth)
{
	if (FCString::Strcmp(Depth, TEXT("TWO")) == 0)
	{
		return 2;
	}
	if (FCString::Strcmp(Depth, TEXT("THREE")) == 0)
	{
		return 3;
	}
	if (FCString::Strcmp(Depth, TEXT("EIGHT")) == 0)
	{
		return 8;
	}
	return 32;
}

static int32 IndependentOpValue(const TCHAR* Shape, const int32 StageIndex)
{
	int32 PatternCount = 2;
	if (FCString::Strcmp(Shape, TEXT("CALL_INDEX_CAST")) == 0
		|| FCString::Strcmp(Shape, TEXT("MEMBER_CALL_INDEX")) == 0)
	{
		PatternCount = 3;
	}
	else if (FCString::Strcmp(Shape, TEXT("CAST_CALL_MEMBER_INDEX")) == 0)
	{
		PatternCount = 4;
	}
	const int32 PatternIndex = StageIndex % PatternCount;
	if (FCString::Strcmp(Shape, TEXT("CALL_MEMBER")) == 0)
	{
		return PatternIndex == 0 ? 1 : 3;
	}
	if (FCString::Strcmp(Shape, TEXT("MEMBER_CALL")) == 0)
	{
		return PatternIndex == 0 ? 3 : 1;
	}
	if (FCString::Strcmp(Shape, TEXT("INDEX_MEMBER")) == 0)
	{
		return PatternIndex == 0 ? 5 : 3;
	}
	if (FCString::Strcmp(Shape, TEXT("MEMBER_INDEX")) == 0)
	{
		return PatternIndex == 0 ? 3 : 5;
	}
	if (FCString::Strcmp(Shape, TEXT("CAST_MEMBER")) == 0)
	{
		return PatternIndex == 0 ? 7 : 3;
	}
	if (FCString::Strcmp(Shape, TEXT("CALL_INDEX_CAST")) == 0)
	{
		return PatternIndex == 0 ? 1 : (PatternIndex == 1 ? 5 : 7);
	}
	if (FCString::Strcmp(Shape, TEXT("MEMBER_CALL_INDEX")) == 0)
	{
		return PatternIndex == 0 ? 3 : (PatternIndex == 1 ? 1 : 5);
	}
	if (PatternIndex == 0)
	{
		return 7;
	}
	if (PatternIndex == 1)
	{
		return 1;
	}
	return PatternIndex == 2 ? 3 : 5;
}

static int32 IndependentExpected(const TCHAR* Context, const TCHAR* Depth, const TCHAR* Shape)
{
	if (FCString::Strcmp(Context, TEXT("CONDITION")) == 0)
	{
		return 1;
	}
	int32 Value = 100;
	const int32 Count = IndependentDepth(Depth);
	for (int32 Stage = 0; Stage < Count; ++Stage)
	{
		Value += IndependentOpValue(Shape, Stage);
	}
	return Value;
}

static FString IndependentNeedle(const TCHAR* Context, const TCHAR* Shape, const TCHAR* State)
{
	if (FCString::Strcmp(State, TEXT("INVALID_INTERMEDIATE")) == 0)
	{
		return TEXT(".BreakToInt()");
	}
	if (FCString::Strcmp(State, TEXT("MISSING_TERMINAL")) == 0)
	{
		return TEXT(".MissingTerminal");
	}
	if (FCString::Strcmp(Context, TEXT("ARGUMENT")) == 0)
	{
		return TEXT("ObserveChain(");
	}
	if (FCString::Strcmp(Context, TEXT("RETURN")) == 0)
	{
		return TEXT("ProduceChainValue_");
	}
	if (FCString::Strcmp(Context, TEXT("CONDITION")) == 0)
	{
		return TEXT("if (");
	}
	if (FCString::Strcmp(Context, TEXT("ASSIGNMENT")) == 0)
	{
		return TEXT("Result = ");
	}
	if (FCString::Strcmp(Shape, TEXT("CALL_MEMBER")) == 0)
	{
		return TEXT(".StepCall()");
	}
	if (FCString::Strcmp(Shape, TEXT("MEMBER_CALL")) == 0)
	{
		return TEXT(".GetMember()");
	}
	if (FCString::Strcmp(Shape, TEXT("CALL_INDEX_CAST")) == 0)
	{
		return TEXT(".StepCall()");
	}
	if (FCString::Strcmp(Shape, TEXT("CAST_MEMBER")) == 0
		|| FCString::Strcmp(Shape, TEXT("CAST_CALL_MEMBER_INDEX")) == 0)
	{
		return TEXT(".opCast()");
	}
	return TEXT("MakeChain()");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kContexts[] = {
		TEXT("INITIALIZER"), TEXT("ARGUMENT"), TEXT("RETURN"), TEXT("CONDITION"), TEXT("ASSIGNMENT")};
	static const TCHAR* const kDepths[] = {TEXT("TWO"), TEXT("THREE"), TEXT("EIGHT"), TEXT("DEEP_BOUNDARY")};
	static const TCHAR* const kShapes[] = {
		TEXT("CALL_MEMBER"), TEXT("MEMBER_CALL"), TEXT("INDEX_MEMBER"), TEXT("MEMBER_INDEX"),
		TEXT("CAST_MEMBER"), TEXT("CALL_INDEX_CAST"), TEXT("MEMBER_CALL_INDEX"), TEXT("CAST_CALL_MEMBER_INDEX")};
	static const TCHAR* const kStates[] = {
		TEXT("VALID"), TEXT("NULL_RECEIVER"), TEXT("INVALID_INTERMEDIATE"),
		TEXT("EXCEPTION_INTERMEDIATE"), TEXT("MISSING_TERMINAL")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(800);
	for (int32 Index = 0; Index < 800; ++Index)
	{
		const TCHAR* const Context = kContexts[Index / 160];
		const TCHAR* const Depth = kDepths[(Index / 40) % 4];
		const TCHAR* const Shape = kShapes[(Index / 5) % 8];
		const TCHAR* const State = kStates[Index % 5];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-EXPR-CHAIN-%s-%s-%s-%s"), Context, Depth, Shape, State);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = FCString::Strcmp(State, TEXT("INVALID_INTERMEDIATE")) == 0
			|| FCString::Strcmp(State, TEXT("MISSING_TERMINAL")) == 0;
		Cell.bFault = FCString::Strcmp(State, TEXT("NULL_RECEIVER")) == 0
			|| FCString::Strcmp(State, TEXT("EXCEPTION_INTERMEDIATE")) == 0;
		Cell.Expected = (Cell.bReject || Cell.bFault) ? 0 : IndependentExpected(Context, Depth, Shape);
		Cell.Needle = IndependentNeedle(Context, Shape, State);
		if (FCString::Strcmp(State, TEXT("NULL_RECEIVER")) == 0)
		{
			Cell.ExceptionText = TEXT("Null pointer access");
		}
		else if (FCString::Strcmp(State, TEXT("EXCEPTION_INTERMEDIATE")) == 0)
		{
			Cell.ExceptionText = TEXT("Expression chain intermediate exception");
		}
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ExprChainGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ExprChainGenerator]")
{
	using namespace ExprChainGeneratorTestHelpers;

	using AngelscriptTest::Generate::EExprChainContext;
	using AngelscriptTest::Generate::EExprChainState;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FExprChainGenerator;
	using AngelscriptTest::Generate::FExprChainParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FExprChainGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-EXPR-CHAIN")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangExprChainInitializerTwoCallMemberValid")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ExprChainGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ExprChainGenerator dump path=%s cases=800 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 480);
	REQUIRE(Cases.Num() == 800);
	REQUIRE(ExpectedCells.Num() == 800);
	CHECK(RejectIds.Num() == 320);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ExprChainGenerator/RepresentativeSources.as"));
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
		else if (Expected.bFault)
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
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			CHECK((GeneratedBody.Contains(TEXT("MakeChain()"))
				|| GeneratedBody.Contains(TEXT("ProduceChainValue_"))));
			if (Representative.Contains(Expected.EntryName))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 320);
	CHECK(FaultCount == 320);

	CHECK(Generator.BuildCaseSource(ProbeCaseId) == Generator.BuildCaseSource(ProbeCaseId));
	CHECK(Aggregate.Contains(TEXT("int EntryLangExprChainInitializerTwoCallMemberValid()")));
	CHECK(CountOccurrences(Aggregate, TEXT("int ObserveChain(int Value)")) == 1);

	FExprChainParams DefaultParams;
	CHECK(Generator.BuildExpressionChainSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildExpressionChainSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildExpressionChainSource(DefaultParams).IsEmpty());
	FExprChainParams InvalidEnum;
	InvalidEnum.Context = static_cast<EExprChainContext>(5);
	CHECK(Generator.BuildExpressionChainSource(InvalidEnum).IsEmpty());
	FExprChainParams RejectParams;
	RejectParams.State = EExprChainState::MissingTerminal;
	CHECK(Generator.BuildExpressionChainSource(RejectParams).IsEmpty());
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
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-EXPR-CHAIN-")) == 800);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 320);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ExprChainGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ExprChainGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

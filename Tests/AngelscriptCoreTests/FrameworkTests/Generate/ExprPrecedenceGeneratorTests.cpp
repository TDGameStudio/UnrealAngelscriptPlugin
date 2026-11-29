#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestExprPrecedenceGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ExprPrecedenceGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString ExpressionNeedle;
	int32 Expected = 0;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-EXPR-PRECEDENCE-UNPARENTHESIZED-MULTIPLICATIVE-ADDITIVE");
static constexpr const TCHAR* ZeroCaseId = TEXT("LANG-EXPR-PRECEDENCE-RIGHT_PARENTHESIZED-MULTIPLICATIVE-ADDITIVE");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static const TCHAR* LevelToken(const int32 Level)
{
	static const TCHAR* const kTokens[] = {
		TEXT("MULTIPLICATIVE"), TEXT("ADDITIVE"), TEXT("SHIFT"), TEXT("RELATIONAL"),
		TEXT("EQUALITY"), TEXT("BITWISE_AND"), TEXT("BITWISE_XOR"), TEXT("BITWISE_OR"),
		TEXT("LOGICAL_AND"), TEXT("LOGICAL_OR"), TEXT("CONDITIONAL"), TEXT("ASSIGNMENT")};
	return kTokens[Level];
}

static const TCHAR* LevelOp(const int32 Level)
{
	static const TCHAR* const kOps[] = {
		TEXT("*"), TEXT("+"), TEXT("<<"), TEXT("<"), TEXT("=="), TEXT("&"),
		TEXT("^"), TEXT("|"), TEXT("&&"), TEXT("||"), TEXT("?"), TEXT("=")};
	return kOps[Level];
}

static bool IndependentContainsFork(const FString& Expression)
{
	const bool bAssignment = Expression.Contains(TEXT(" = ")) || Expression.Contains(TEXT(" += "));
	const bool bCustomLogical =
		(Expression.Contains(TEXT("&&")) || Expression.Contains(TEXT("||"))) && !Expression.Contains(TEXT("Q"));
	const bool bConditionalWithComparison = Expression.Contains(TEXT("?"))
		&& (Expression.Contains(TEXT(" < ")) || Expression.Contains(TEXT(" >= "))
			|| Expression.Contains(TEXT(" == ")) || Expression.Contains(TEXT(" != ")));
	return bAssignment || bCustomLogical || bConditionalWithComparison;
}

static void IndependentForms(const int32 Left, const int32 Right, FString& Unparen, FString& LeftParen, FString& RightParen, bool& bUsesLeft)
{
	const TCHAR* const L = LevelOp(Left);
	const TCHAR* const R = LevelOp(Right);
	bUsesLeft = false;
	if (Left <= 9 && Right <= 9)
	{
		Unparen = FString::Printf(TEXT("A %s B %s C"), L, R);
		LeftParen = FString::Printf(TEXT("(A %s B) %s C"), L, R);
		RightParen = FString::Printf(TEXT("A %s (B %s C)"), L, R);
		const bool bLeftBit = Left >= 5 && Left <= 7;
		const bool bRightBit = Right >= 5 && Right <= 7;
		const bool bLeftRel = Left == 3 || Left == 4;
		const bool bRightRel = Right == 3 || Right == 4;
		const bool bForkBit = (bLeftBit && bRightRel) || (bRightBit && bLeftRel);
		bUsesLeft = bForkBit ? !(Left <= Right) : (Left <= Right);
		return;
	}
	if (Left == 10 && Right == 10)
	{
		Unparen = TEXT("A ? B : C ? D : E");
		LeftParen = TEXT("(A ? B : C) ? D : E");
		RightParen = TEXT("A ? B : (C ? D : E)");
		return;
	}
	if (Left == 10 && Right == 11)
	{
		Unparen = TEXT("A ? B : C = D");
		LeftParen = TEXT("(A ? B : C) = D");
		RightParen = TEXT("A ? B : (C = D)");
		return;
	}
	if (Left == 11 && Right == 10)
	{
		Unparen = TEXT("A = B ? C : D");
		LeftParen = TEXT("(A = B) ? C : D");
		RightParen = TEXT("A = (B ? C : D)");
		return;
	}
	if (Left == 11 && Right == 11)
	{
		Unparen = TEXT("A = B = C");
		LeftParen = TEXT("(A = B) = C");
		RightParen = TEXT("A = (B = C)");
		return;
	}
	if (Left == 10)
	{
		Unparen = FString::Printf(TEXT("A ? B : C %s D"), R);
		LeftParen = FString::Printf(TEXT("(A ? B : C) %s D"), R);
		RightParen = FString::Printf(TEXT("A ? B : (C %s D)"), R);
		return;
	}
	if (Right == 10)
	{
		Unparen = FString::Printf(TEXT("A %s B ? C : D"), L);
		LeftParen = FString::Printf(TEXT("(A %s B) ? C : D"), L);
		RightParen = FString::Printf(TEXT("A %s (B ? C : D)"), L);
		bUsesLeft = true;
		return;
	}
	if (Left == 11)
	{
		Unparen = FString::Printf(TEXT("A = B %s C"), R);
		LeftParen = FString::Printf(TEXT("(A = B) %s C"), R);
		RightParen = FString::Printf(TEXT("A = (B %s C)"), R);
		return;
	}
	Unparen = FString::Printf(TEXT("A %s B ? C : D = E"), L);
	LeftParen = FString::Printf(TEXT("((A %s B) ? C : D) = E"), L);
	RightParen = FString::Printf(TEXT("(A %s B) ? C : (D = E)"), L);
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kGroupings[] = {
		TEXT("UNPARENTHESIZED"), TEXT("LEFT_PARENTHESIZED"), TEXT("RIGHT_PARENTHESIZED")};
	TArray<FExpectedCell> Cells;
	Cells.SetNum(432);
	for (int32 Index = 0; Index < 432; ++Index)
	{
		const int32 Grouping = Index / 144;
		const int32 Left = (Index / 12) % 12;
		const int32 Right = Index % 12;
		FString Unparen;
		FString LeftParen;
		FString RightParen;
		bool bUsesLeft = false;
		IndependentForms(Left, Right, Unparen, LeftParen, RightParen, bUsesLeft);
		const bool bReject = IndependentContainsFork(Unparen)
			|| IndependentContainsFork(LeftParen)
			|| IndependentContainsFork(RightParen);
		FString Selected = Unparen;
		bool bSelectedLeft = bUsesLeft;
		if (Grouping == 1)
		{
			Selected = LeftParen;
			bSelectedLeft = true;
		}
		else if (Grouping == 2)
		{
			Selected = RightParen;
			bSelectedLeft = false;
		}
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-EXPR-PRECEDENCE-%s-%s-%s"),
			kGroupings[Grouping],
			LevelToken(Left),
			LevelToken(Right));
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.ExpressionNeedle = Selected;
		Cell.bReject = bReject;
		Cell.Expected = bReject ? 0 : (bSelectedLeft ? 1 : 0);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ExprPrecedenceGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ExprPrecedenceGenerator]")
{
	using namespace ExprPrecedenceGeneratorTestHelpers;

	using AngelscriptTest::Generate::EExprPrecedenceGrouping;
	using AngelscriptTest::Generate::EExprPrecedenceLevel;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FExprPrecedenceGenerator;
	using AngelscriptTest::Generate::FExprPrecedenceParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FExprPrecedenceGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-EXPR-PRECEDENCE")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangExprPrecedenceUnparenthesizedMultiplicativeAdditive")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ExprPrecedenceGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ExprPrecedenceGenerator dump path=%s cases=432 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 231);
	REQUIRE(Cases.Num() == 432);
	REQUIRE(ExpectedCells.Num() == 432);
	CHECK(RejectIds.Num() == 201);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ExprPrecedenceGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 ZeroCount = 0;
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
			CHECK(RejectSource.Contains(Expected.ExpressionNeedle));
			CHECK(RejectSource.Contains(TEXT("return ObservePrecedence(")));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Cases[Index].bLimitedObservation);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.ExpressionNeedle));
			CHECK(GeneratedBody.Contains(TEXT("FPrecedenceProbe A(2, true);")));
			CHECK(GeneratedBody.Contains(TEXT("return ObservePrecedence(")));
			if (Expected.Expected == 0)
			{
				++ZeroCount;
			}
		}
		if (Representative.Contains(Expected.EntryName))
		{
			const FString CaseSource = Expected.bReject
				? Generator.BuildRejectSource(Expected.CaseId)
				: Generator.BuildCaseSource(Expected.CaseId);
			FString GeneratedBody;
			CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}
	CHECK(RejectCount == 201);
	CHECK(ZeroCount > 0);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangExprPrecedenceUnparenthesizedMultiplicativeAdditive()")));
	CHECK(OwnedCase.Contains(TEXT("A * B + C")));
	CHECK(CountOccurrences(Aggregate, TEXT("struct FPrecedenceProbe")) == 1);

	FExprPrecedenceParams DefaultParams;
	CHECK(Generator.BuildPrecedenceSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildPrecedenceSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildPrecedenceSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildPrecedenceSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Left = static_cast<EExprPrecedenceLevel>(12);
	CHECK(Generator.BuildPrecedenceSource(DefaultParams).IsEmpty());
	FExprPrecedenceParams RejectParams;
	RejectParams.Left = EExprPrecedenceLevel::LogicalAnd;
	CHECK(Generator.BuildPrecedenceSource(RejectParams).IsEmpty());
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

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-EXPR-PRECEDENCE-")) == 432);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 201);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ExprPrecedenceGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ExprPrecedenceGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

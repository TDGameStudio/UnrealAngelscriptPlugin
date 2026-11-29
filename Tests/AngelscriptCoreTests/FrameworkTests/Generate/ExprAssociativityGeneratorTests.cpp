#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestExprAssociativityGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ExprAssociativityGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId =
	TEXT("LANG-EXPR-ASSOCIATIVITY-UNPARENTHESIZED-MULTIPLICATIVE-REPEATED_OPERATOR");
static constexpr const TCHAR* ZeroCaseId =
	TEXT("LANG-EXPR-ASSOCIATIVITY-RIGHT_PARENTHESIZED-MULTIPLICATIVE-REPEATED_OPERATOR");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-EXPR-CHAIN-INITIALIZER-TWO-CALL_MEMBER-VALID");

static bool IndependentReject(const TCHAR* Level, const TCHAR* Sequence)
{
	if (FCString::Strcmp(Level, TEXT("ASSIGNMENT")) == 0)
	{
		return true;
	}
	if (FCString::Strcmp(Sequence, TEXT("REPEATED_OPERATOR")) != 0)
	{
		return false;
	}
	return FCString::Strcmp(Level, TEXT("LOGICAL_AND")) == 0
		|| FCString::Strcmp(Level, TEXT("LOGICAL_OR")) == 0;
}

static bool IndependentUsesLeft(const TCHAR* Grouping, const TCHAR* Level)
{
	if (FCString::Strcmp(Grouping, TEXT("LEFT_PARENTHESIZED")) == 0)
	{
		return true;
	}
	if (FCString::Strcmp(Grouping, TEXT("RIGHT_PARENTHESIZED")) == 0)
	{
		return false;
	}
	return FCString::Strcmp(Level, TEXT("CONDITIONAL")) != 0
		&& FCString::Strcmp(Level, TEXT("ASSIGNMENT")) != 0;
}

static FString IndependentNeedle(const TCHAR* Grouping, const TCHAR* Level, const TCHAR* Sequence)
{
	const bool bMixed = FCString::Strcmp(Sequence, TEXT("MIXED_SAME_LEVEL")) == 0;
	const bool bLeft = FCString::Strcmp(Grouping, TEXT("LEFT_PARENTHESIZED")) == 0;
	const bool bRight = FCString::Strcmp(Grouping, TEXT("RIGHT_PARENTHESIZED")) == 0;
	if (FCString::Strcmp(Level, TEXT("CONDITIONAL")) == 0)
	{
		if (bMixed)
		{
			if (bLeft)
			{
				return TEXT("(A ? B : C) ? D : E");
			}
			return bRight ? TEXT("A ? (B ? C : D) : E") : TEXT("A ? B ? C : D : E");
		}
		if (bLeft)
		{
			return TEXT("(A ? B : C) ? D : E");
		}
		return bRight ? TEXT("A ? B : (C ? D : E)") : TEXT("A ? B : C ? D : E");
	}
	if (FCString::Strcmp(Level, TEXT("ASSIGNMENT")) == 0)
	{
		const TCHAR* const First = bMixed ? TEXT("+=") : TEXT("=");
		if (bLeft)
		{
			return FString::Printf(TEXT("(A %s B) = C"), First);
		}
		return bRight
			? FString::Printf(TEXT("A %s (B = C)"), First)
			: FString::Printf(TEXT("A %s B = C"), First);
	}

	const TCHAR* Primary = TEXT("*");
	const TCHAR* Secondary = TEXT("/");
	bool bDistinct = true;
	if (FCString::Strcmp(Level, TEXT("ADDITIVE")) == 0)
	{
		Primary = TEXT("+");
		Secondary = TEXT("-");
	}
	else if (FCString::Strcmp(Level, TEXT("SHIFT")) == 0)
	{
		Primary = TEXT("<<");
		Secondary = TEXT(">>");
	}
	else if (FCString::Strcmp(Level, TEXT("RELATIONAL")) == 0)
	{
		Primary = TEXT("<");
		Secondary = TEXT(">=");
	}
	else if (FCString::Strcmp(Level, TEXT("EQUALITY")) == 0)
	{
		Primary = TEXT("==");
		Secondary = TEXT("!=");
	}
	else if (FCString::Strcmp(Level, TEXT("BITWISE_AND")) == 0)
	{
		Primary = TEXT("&");
		Secondary = TEXT("&");
		bDistinct = false;
	}
	else if (FCString::Strcmp(Level, TEXT("BITWISE_XOR")) == 0)
	{
		Primary = TEXT("^");
		Secondary = TEXT("^");
		bDistinct = false;
	}
	else if (FCString::Strcmp(Level, TEXT("BITWISE_OR")) == 0)
	{
		Primary = TEXT("|");
		Secondary = TEXT("|");
		bDistinct = false;
	}
	else if (FCString::Strcmp(Level, TEXT("LOGICAL_AND")) == 0)
	{
		Primary = TEXT("&&");
		Secondary = TEXT("&&");
		bDistinct = false;
	}
	else if (FCString::Strcmp(Level, TEXT("LOGICAL_OR")) == 0)
	{
		Primary = TEXT("||");
		Secondary = TEXT("||");
		bDistinct = false;
	}

	const TCHAR* const RightToken = bMixed ? Secondary : Primary;
	const TCHAR* const Middle = bMixed && !bDistinct ? TEXT("Q") : TEXT("B");
	if (bLeft)
	{
		return FString::Printf(TEXT("(A %s %s) %s C"), Primary, Middle, RightToken);
	}
	if (bRight)
	{
		return FString::Printf(TEXT("A %s (%s %s C)"), Primary, Middle, RightToken);
	}
	return FString::Printf(TEXT("A %s %s %s C"), Primary, Middle, RightToken);
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kGroupings[] = {
		TEXT("UNPARENTHESIZED"), TEXT("LEFT_PARENTHESIZED"), TEXT("RIGHT_PARENTHESIZED")};
	static const TCHAR* const kLevels[] = {
		TEXT("MULTIPLICATIVE"), TEXT("ADDITIVE"), TEXT("SHIFT"), TEXT("RELATIONAL"),
		TEXT("EQUALITY"), TEXT("BITWISE_AND"), TEXT("BITWISE_XOR"), TEXT("BITWISE_OR"),
		TEXT("LOGICAL_AND"), TEXT("LOGICAL_OR"), TEXT("CONDITIONAL"), TEXT("ASSIGNMENT")};
	static const TCHAR* const kSequences[] = {TEXT("REPEATED_OPERATOR"), TEXT("MIXED_SAME_LEVEL")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(72);
	for (int32 Index = 0; Index < 72; ++Index)
	{
		const TCHAR* const Grouping = kGroupings[Index / 24];
		const TCHAR* const Level = kLevels[(Index / 2) % 12];
		const TCHAR* const Sequence = kSequences[Index % 2];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-EXPR-ASSOCIATIVITY-%s-%s-%s"), Grouping, Level, Sequence);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Level, Sequence);
		Cell.Expected = Cell.bReject ? 0 : (IndependentUsesLeft(Grouping, Level) ? 1 : 0);
		Cell.Needle = IndependentNeedle(Grouping, Level, Sequence);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ExprAssociativityGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ExprAssociativityGenerator]")
{
	using namespace ExprAssociativityGeneratorTestHelpers;

	using AngelscriptTest::Generate::EExprAssociativityGrouping;
	using AngelscriptTest::Generate::EExprAssociativityLevel;
	using AngelscriptTest::Generate::EExprAssociativitySequence;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FExprAssociativityGenerator;
	using AngelscriptTest::Generate::FExprAssociativityParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FExprAssociativityGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-EXPR-ASSOCIATIVITY")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangExprAssociativityUnparenthesizedMultiplicativeRepeatedOperator")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ExprAssociativityGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ExprAssociativityGenerator dump path=%s cases=72 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 60);
	REQUIRE(Cases.Num() == 72);
	REQUIRE(ExpectedCells.Num() == 72);
	CHECK(RejectIds.Num() == 12);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ExprAssociativityGenerator/RepresentativeSources.as"));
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
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			if (Representative.Contains(Expected.EntryName))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Cases[Index].bLimitedObservation);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			CHECK(GeneratedBody.Contains(TEXT("FPrecedenceProbe A(2, true);")));
			CHECK(GeneratedBody.Contains(TEXT("return ObservePrecedence(")));
			if (Expected.Expected == 0)
			{
				++ZeroCount;
			}
			if (Representative.Contains(Expected.EntryName))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 12);
	CHECK(ZeroCount > 0);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangExprAssociativityUnparenthesizedMultiplicativeRepeatedOperator()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangExprAssociativityUnparenthesizedMultiplicativeRepeatedOperator()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));
	CHECK(CountOccurrences(Aggregate, TEXT("struct FPrecedenceProbe")) == 1);
	CHECK(CountOccurrences(Dump, TEXT("struct FPrecedenceProbe")) == 13);

	FExprAssociativityParams DefaultParams;
	CHECK(Generator.BuildPrecedenceSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildPrecedenceSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildPrecedenceSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildPrecedenceSource(DefaultParams).IsEmpty());
	FExprAssociativityParams InvalidEnum;
	InvalidEnum.Level = static_cast<EExprAssociativityLevel>(12);
	CHECK(Generator.BuildPrecedenceSource(InvalidEnum).IsEmpty());
	FExprAssociativityParams RejectParams;
	RejectParams.Level = EExprAssociativityLevel::Assignment;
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
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == ExpectedCells[0].Expected);

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/ExprAssociativityGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\ExprAssociativityGenerator.as"))));
	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-EXPR-ASSOCIATIVITY-")) == 72);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 12);
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		if (!Expected.bReject)
		{
			FString DumpBody;
			CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
			FString AggregateBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
			CHECK(DumpBody == AggregateBody);
		}
	}
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ExprAssociativityGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ExprAssociativityGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

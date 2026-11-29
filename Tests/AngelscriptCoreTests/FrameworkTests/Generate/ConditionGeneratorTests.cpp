#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestConditionGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"


namespace ConditionGeneratorTest
{
struct FConditionExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString ConditionNeedle;
	FString StatementNeedle;
	int32 Packed = 0;
	bool bReject = false;
};

constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");
constexpr const TCHAR* CatalogExample = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL");
constexpr const TCHAR* ZeroCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-FALSE");

int32 IndependentPacked(const TCHAR* Statement, const TCHAR* Condition, const TCHAR* Truth)
{
	if (FCString::Strcmp(Condition, TEXT("INVALID_TYPE")) == 0)
	{
		return 0;
	}
	const bool bTruth = FCString::Strcmp(Truth, TEXT("TRUE")) == 0;
	const int32 Trace = (FCString::Strcmp(Statement, TEXT("DO_WHILE")) == 0 || bTruth) ? 1 : 0;
	if (FCString::Strcmp(Condition, TEXT("SIDE_EFFECT_CALL")) != 0)
	{
		return Trace * 10;
	}
	const bool bRepeated = FCString::Strcmp(Statement, TEXT("WHILE")) == 0
		|| FCString::Strcmp(Statement, TEXT("FOR")) == 0;
	const int32 EvaluationCount = (bTruth && bRepeated) ? 2 : 1;
	return Trace * 10 + EvaluationCount;
}

FString IndependentConditionNeedle(const TCHAR* Condition, const bool bTruth)
{
	if (FCString::Strcmp(Condition, TEXT("BOOL_LITERAL")) == 0)
	{
		return bTruth ? TEXT("true") : TEXT("false");
	}
	if (FCString::Strcmp(Condition, TEXT("VARIABLE")) == 0)
	{
		return TEXT("ConditionValue");
	}
	if (FCString::Strcmp(Condition, TEXT("COMPARISON")) == 0)
	{
		return bTruth ? TEXT("2 > 1") : TEXT("2 < 1");
	}
	if (FCString::Strcmp(Condition, TEXT("LOGICAL")) == 0)
	{
		return bTruth ? TEXT("ConditionValue && true") : TEXT("ConditionValue && false");
	}
	if (FCString::Strcmp(Condition, TEXT("SIDE_EFFECT_CALL")) == 0)
	{
		return TEXT("EvaluateCondition(ConditionValue, EvaluationCount)");
	}
	if (FCString::Strcmp(Condition, TEXT("OVERLOADED_CONVERSION")) == 0)
	{
		return TEXT("FConditionValue(ConditionValue)");
	}
	return TEXT("FInvalidCondition()");
}

FString IndependentStatementNeedle(const TCHAR* Statement, const FString& ConditionNeedle)
{
	if (FCString::Strcmp(Statement, TEXT("IF")) == 0)
	{
		return FString::Printf(TEXT("if (%s)"), *ConditionNeedle);
	}
	if (FCString::Strcmp(Statement, TEXT("WHILE")) == 0)
	{
		return FString::Printf(TEXT("while ((%s) && Guard < 1)"), *ConditionNeedle);
	}
	if (FCString::Strcmp(Statement, TEXT("DO_WHILE")) == 0)
	{
		return FString::Printf(TEXT("while ((%s) && Guard < 1);"), *ConditionNeedle);
	}
	return FString::Printf(TEXT("for (; (%s) && Guard < 1; ++Guard)"), *ConditionNeedle);
}

TArray<FConditionExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kStatements[] = {TEXT("IF"), TEXT("WHILE"), TEXT("DO_WHILE"), TEXT("FOR")};
	static const TCHAR* const kConditions[] = {
		TEXT("BOOL_LITERAL"), TEXT("VARIABLE"), TEXT("COMPARISON"), TEXT("LOGICAL"),
		TEXT("SIDE_EFFECT_CALL"), TEXT("OVERLOADED_CONVERSION"), TEXT("INVALID_TYPE")};
	static const TCHAR* const kTruths[] = {TEXT("FALSE"), TEXT("TRUE")};

	TArray<FConditionExpectedCell> Cells;
	Cells.SetNum(56);
	for (int32 Index = 0; Index < 56; ++Index)
	{
		const TCHAR* const Statement = kStatements[Index / 14];
		const TCHAR* const Condition = kConditions[(Index / 2) % 7];
		const TCHAR* const Truth = kTruths[Index % 2];
		const bool bTruth = FCString::Strcmp(Truth, TEXT("TRUE")) == 0;
		FConditionExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CF-CONDITION-%s-%s-%s"), Statement, Condition, Truth);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.ConditionNeedle = IndependentConditionNeedle(Condition, bTruth);
		Cell.StatementNeedle = IndependentStatementNeedle(Statement, Cell.ConditionNeedle);
		Cell.Packed = IndependentPacked(Statement, Condition, Truth);
		Cell.bReject = FCString::Strcmp(Condition, TEXT("INVALID_TYPE")) == 0;
	}
	return Cells;
}

FString ExpectedDeclaration(const FConditionExpectedCell& Cell)
{
	if (Cell.bReject)
	{
		return FString();
	}
	return FString::Printf(TEXT("int %s()"), *Cell.EntryName);
}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ConditionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ConditionGenerator]")
{
	using ConditionGeneratorTest::BuildExpectedCells;
	using ConditionGeneratorTest::CatalogExample;
	using ConditionGeneratorTest::ExpectedDeclaration;
	using ConditionGeneratorTest::FConditionExpectedCell;
	using ConditionGeneratorTest::ProbeCaseId;
	using ConditionGeneratorTest::ZeroCaseId;
	using AngelscriptTest::Generate::EConditionExpr;
	using AngelscriptTest::Generate::EConditionStatement;
	using AngelscriptTest::Generate::EConditionTruth;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FConditionGenerator;
	using AngelscriptTest::Generate::FConditionParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FConditionExpectedCell> ExpectedCells = BuildExpectedCells();
	FConditionGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CF-CONDITION")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangCfConditionIfBoolLiteralTrue")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile = AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ConditionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ConditionGenerator dump path=%s cases=56 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 48);
	REQUIRE(Cases.Num() == 56);
	REQUIRE(ExpectedCells.Num() == 56);
	CHECK(RejectIds.Num() == 8);

	int32 RejectCount = 0;
	int32 PrefixMatches = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FConditionExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == ExpectedDeclaration(Expected));
		if (Expected.CaseId.StartsWith(CatalogExample))
		{
			++PrefixMatches;
		}
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedException.IsEmpty());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(TEXT("FInvalidCondition()")));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
		}
		else
		{
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Packed);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Packed);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
		CHECK_FALSE(Cases[Index].bLimitedObservation);
	}
	CHECK(RejectCount == 8);
	CHECK(PrefixMatches == 2);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK(OwnedAgain == OwnedCase);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangCfConditionIfBoolLiteralTrue()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangCfConditionIfBoolLiteralTrue()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("FInvalidCondition()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FConditionParams DefaultParams;
	const FString DefaultSingle = Generator.BuildConditionSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FConditionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildConditionSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	CHECK(CountOccurrences(Aggregate, TEXT("struct FConditionValue")) == 1);
	CHECK(CountOccurrences(Dump, TEXT("class FInvalidCondition")) == 9);
	CHECK(CountOccurrences(Aggregate, TEXT("bool EvaluateCondition")) == 1);

	const FString Representative = LoadGold(TEXT("LanguageGenerators/ConditionGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FConditionExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.StatementNeedle));
		CHECK(GeneratedBody.Contains(TEXT("return Trace * 10 + EvaluationCount;")));
		if (Expected.bReject)
		{
			CHECK(GeneratedBody.Contains(TEXT("FInvalidCondition()")));
		}
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FConditionParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildConditionSource(InvalidName).IsEmpty());
	FConditionParams InvalidEnum = DefaultParams;
	InvalidEnum.Statement = static_cast<EConditionStatement>(4);
	CHECK(Generator.BuildConditionSource(InvalidEnum).IsEmpty());
	FConditionParams RejectParams = DefaultParams;
	RejectParams.Condition = EConditionExpr::InvalidType;
	CHECK(Generator.BuildConditionSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK(Generator.BuildRejectSource(ProbeCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);
	CHECK(Generator.GetExpected(ZeroCaseId) == 0);
	bool bFoundZeroCase = false;
	for (const FGeneratedCaseInfo& Info : Cases)
	{
		if (Info.CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Info.ExpectedReturn.IsSet());
			CHECK(Info.ExpectedReturn.Get(MIN_int32) == 0);
		}
	}
	CHECK(bFoundZeroCase);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == ExpectedCells[0].Packed);

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/ConditionGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\ConditionGenerator.as"))));
	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CF-CONDITION-")) == 56);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 8);
	for (const FConditionExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		if (!Expected.bReject)
		{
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
		TEXT("C:/no-such-root/ConditionGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ConditionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

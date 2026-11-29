#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestLoopCondTransferGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace LoopCondTransferGeneratorTest
{
struct FLoopCondExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString HeaderNeedle;
	FString ConditionNeedle;
	int32 Expected = 0;
};

constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CF-LOOP-COND-TRANSFER-DEPTH-WHILE-VARIABLE-ZERO-NONE");
constexpr const TCHAR* ZeroCaseId = TEXT("LANG-CF-LOOP-COND-TRANSFER-DEPTH-WHILE-VARIABLE-ZERO-NONE");

int32 IndependentLimit(const TCHAR* Count)
{
	if (FCString::Strcmp(Count, TEXT("ONE")) == 0)
	{
		return 1;
	}
	if (FCString::Strcmp(Count, TEXT("TWO")) == 0)
	{
		return 2;
	}
	return 0;
}

int32 IndependentBodyCalls(const TCHAR* Count, const TCHAR* Transfer)
{
	const int32 Limit = IndependentLimit(Count);
	if (FCString::Strcmp(Transfer, TEXT("BREAK")) == 0)
	{
		return FMath::Min(Limit, 1);
	}
	if (FCString::Strcmp(Transfer, TEXT("RETURN")) == 0)
	{
		return Limit > 0 ? 1 : 0;
	}
	return Limit;
}

int32 IndependentConditionCalls(const TCHAR* Loop, const TCHAR* Condition, const TCHAR* Count, const TCHAR* Transfer)
{
	if (FCString::Strcmp(Condition, TEXT("SIDE_EFFECT")) != 0)
	{
		return 0;
	}
	const int32 BodyCalls = IndependentBodyCalls(Count, Transfer);
	const bool bBreakOrReturn = FCString::Strcmp(Transfer, TEXT("BREAK")) == 0
		|| FCString::Strcmp(Transfer, TEXT("RETURN")) == 0;
	if (FCString::Strcmp(Loop, TEXT("DO_WHILE")) == 0)
	{
		return bBreakOrReturn ? 0 : BodyCalls;
	}
	return 1 + (bBreakOrReturn ? 0 : BodyCalls);
}

int32 IndependentExpected(const TCHAR* Loop, const TCHAR* Condition, const TCHAR* Count, const TCHAR* Transfer)
{
	const int32 BodyCalls = IndependentBodyCalls(Count, Transfer);
	const int32 ConditionCalls = IndependentConditionCalls(Loop, Condition, Count, Transfer);
	if (FCString::Strcmp(Transfer, TEXT("RETURN")) == 0 && IndependentLimit(Count) > 0)
	{
		return 1000 + BodyCalls * 100 + ConditionCalls;
	}
	return BodyCalls * 100 + ConditionCalls;
}

FString IndependentConditionNeedle(const TCHAR* Condition)
{
	if (FCString::Strcmp(Condition, TEXT("COMPARISON")) == 0)
	{
		return TEXT("Index < Limit");
	}
	if (FCString::Strcmp(Condition, TEXT("LOGICAL")) == 0)
	{
		return TEXT("(Index < Limit) && (Limit >= 0)");
	}
	if (FCString::Strcmp(Condition, TEXT("NEGATED")) == 0)
	{
		return TEXT("!(Index >= Limit)");
	}
	if (FCString::Strcmp(Condition, TEXT("SIDE_EFFECT")) == 0)
	{
		return TEXT("CheckCondition(Index, Limit)");
	}
	return TEXT("KeepGoing");
}

FString IndependentHeaderNeedle(const TCHAR* Loop, const FString& ConditionNeedle)
{
	if (FCString::Strcmp(Loop, TEXT("DO_WHILE")) == 0)
	{
		return TEXT("do");
	}
	if (FCString::Strcmp(Loop, TEXT("FOR")) == 0)
	{
		return FString::Printf(TEXT("for (; %s; ++Index)"), *ConditionNeedle);
	}
	return FString::Printf(TEXT("while (%s)"), *ConditionNeedle);
}

TArray<FLoopCondExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kLoops[] = {TEXT("WHILE"), TEXT("DO_WHILE"), TEXT("FOR")};
	static const TCHAR* const kConditions[] = {
		TEXT("VARIABLE"), TEXT("COMPARISON"), TEXT("LOGICAL"), TEXT("NEGATED"), TEXT("SIDE_EFFECT")};
	static const TCHAR* const kCounts[] = {TEXT("ZERO"), TEXT("ONE"), TEXT("TWO")};
	static const TCHAR* const kTransfers[] = {TEXT("NONE"), TEXT("BREAK"), TEXT("CONTINUE"), TEXT("RETURN")};

	TArray<FLoopCondExpectedCell> Cells;
	Cells.SetNum(180);
	for (int32 Index = 0; Index < 180; ++Index)
	{
		const TCHAR* const Loop = kLoops[Index / 60];
		const TCHAR* const Condition = kConditions[(Index / 12) % 5];
		const TCHAR* const Count = kCounts[(Index / 4) % 3];
		const TCHAR* const Transfer = kTransfers[Index % 4];
		FLoopCondExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-CF-LOOP-COND-TRANSFER-DEPTH-%s-%s-%s-%s"),
			Loop,
			Condition,
			Count,
			Transfer);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.ConditionNeedle = IndependentConditionNeedle(Condition);
		Cell.HeaderNeedle = IndependentHeaderNeedle(Loop, Cell.ConditionNeedle);
		Cell.Expected = IndependentExpected(Loop, Condition, Count, Transfer);
	}
	return Cells;
}

FString ExpectedDeclaration(const FLoopCondExpectedCell& Cell)
{
	return FString::Printf(TEXT("int %s()"), *Cell.EntryName);
}
}

namespace
{
	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.LoopCondTransferGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][LoopCondTransferGenerator]")
{
	using LoopCondTransferGeneratorTest::BuildExpectedCells;
	using LoopCondTransferGeneratorTest::ExpectedDeclaration;
	using LoopCondTransferGeneratorTest::FLoopCondExpectedCell;
	using LoopCondTransferGeneratorTest::ProbeCaseId;
	using LoopCondTransferGeneratorTest::ZeroCaseId;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::ELoopCondCount;
	using AngelscriptTest::Generate::ELoopCondExpr;
	using AngelscriptTest::Generate::ELoopCondLoop;
	using AngelscriptTest::Generate::ELoopCondTransfer;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FLoopCondTransferGenerator;
	using AngelscriptTest::Generate::FLoopCondTransferParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FLoopCondExpectedCell> ExpectedCells = BuildExpectedCells();
	FLoopCondTransferGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-CF-LOOP-COND-TRANSFER-DEPTH"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangCfLoopCondTransferDepthWhileVariableZeroNone"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("LoopCondTransferGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("LoopCondTransferGenerator dump path=%s cases=180 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (180));
	REQUIRE((Cases.Num()) == (180));
	REQUIRE((ExpectedCells.Num()) == (180));

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FLoopCondExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (ExpectedDeclaration(Expected)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		CHECK(Cases[Index].ExpectedException.IsEmpty());
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("GetConditionCalls")));
		CHECK_FALSE(Cases[Index].bLimitedObservation);
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
	}
	CHECK((RejectCount) == (0));

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK((OwnedAgain) == (OwnedCase));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangCfLoopCondTransferDepthWhileVariableZeroNone()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangCfLoopCondTransferDepthWhileVariableZeroNone()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FLoopCondTransferParams DefaultParams;
	const FString DefaultSingle = Generator.BuildLoopCondSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FLoopCondTransferParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildLoopCondSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/LoopCondTransferGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FLoopCondExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.HeaderNeedle));
		CHECK(GeneratedBody.Contains(Expected.ConditionNeedle));
		CHECK((GeneratedBody.Contains(TEXT("return BodyCalls * 100 + GetConditionCalls();"))
			|| GeneratedBody.Contains(TEXT("return 1000 + BodyCalls * 100 + GetConditionCalls();"))
			|| GeneratedBody.Contains(TEXT("return 0;"))));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FLoopCondTransferParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildLoopCondSource(InvalidName).IsEmpty());
	FLoopCondTransferParams InvalidEnum = DefaultParams;
	InvalidEnum.Loop = static_cast<ELoopCondLoop>(3);
	CHECK(Generator.BuildLoopCondSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK((Generator.GetExpected(ZeroCaseId)) == (0));
	bool bFoundZeroCase = false;
	for (const FGeneratedCaseInfo& Info : Cases)
	{
		if (Info.CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Info.ExpectedReturn.IsSet());
			CHECK((Info.ExpectedReturn.Get(MIN_int32)) == (0));
		}
	}
	CHECK(bFoundZeroCase);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Expected));

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/LoopCondTransferGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\LoopCondTransferGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-CF-LOOP-COND-TRANSFER-DEPTH-"))) == (180));
	for (const FLoopCondExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		FString AggregateBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
		CHECK((DumpBody) == (AggregateBody));
	}
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/LoopCondTransferGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("LoopCondTransferGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestLoopDepthGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace LoopDepthGeneratorTest
{
struct FLoopDepthExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString LoopHeaderNeedle;
	int32 Packed = 0;
	int32 Limit = 0;
};

constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CF-LOOP-DEPTH-WHILE-ZERO-NONE");
constexpr const TCHAR* ZeroCaseId = TEXT("LANG-CF-LOOP-DEPTH-DO_WHILE-ZERO-NONE");
constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

int32 CountLimit(const TCHAR* Count)
{
	if (FCString::Strcmp(Count, TEXT("ONE")) == 0)
	{
		return 1;
	}
	if (FCString::Strcmp(Count, TEXT("TWO")) == 0)
	{
		return 2;
	}
	if (FCString::Strcmp(Count, TEXT("MANY")) == 0)
	{
		return 4;
	}
	return 0;
}

int32 IndependentPacked(const TCHAR* Loop, const TCHAR* Count, const TCHAR* Transfer)
{
	const int32 Limit = CountLimit(Count);
	const bool bDoWhile = FCString::Strcmp(Loop, TEXT("DO_WHILE")) == 0;
	int32 BodyCount = 0;
	int32 ConditionCount = 0;
	int32 IncrementCount = 0;
	if (Limit == 0)
	{
		ConditionCount = bDoWhile ? 0 : 1;
	}
	else if (FCString::Strcmp(Transfer, TEXT("BREAK")) == 0 || FCString::Strcmp(Transfer, TEXT("RETURN")) == 0)
	{
		BodyCount = 1;
		ConditionCount = bDoWhile ? 0 : 1;
	}
	else
	{
		BodyCount = Limit;
		ConditionCount = bDoWhile ? Limit : Limit + 1;
		IncrementCount = Limit;
	}
	return BodyCount * 100 + ConditionCount * 10 + IncrementCount;
}

FString IndependentLoopHeaderNeedle(const TCHAR* Loop)
{
	if (FCString::Strcmp(Loop, TEXT("WHILE")) == 0)
	{
		return TEXT("while (CountCondition(Index, Limit, ConditionCount))");
	}
	if (FCString::Strcmp(Loop, TEXT("DO_WHILE")) == 0)
	{
		return TEXT("while (CountCondition(Index, Limit, ConditionCount));");
	}
	return TEXT("for (Index = 0; CountCondition(Index, Limit, ConditionCount); CountIncrement(Index, IncrementCount))");
}

TArray<FLoopDepthExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kLoops[] = {TEXT("WHILE"), TEXT("DO_WHILE"), TEXT("FOR")};
	static const TCHAR* const kCounts[] = {TEXT("ZERO"), TEXT("ONE"), TEXT("TWO"), TEXT("MANY")};
	static const TCHAR* const kTransfers[] = {TEXT("NONE"), TEXT("BREAK"), TEXT("CONTINUE"), TEXT("RETURN")};

	TArray<FLoopDepthExpectedCell> Cells;
	Cells.SetNum(48);
	for (int32 Index = 0; Index < 48; ++Index)
	{
		const TCHAR* const Loop = kLoops[Index / 16];
		const TCHAR* const Count = kCounts[(Index / 4) % 4];
		const TCHAR* const Transfer = kTransfers[Index % 4];
		FLoopDepthExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CF-LOOP-DEPTH-%s-%s-%s"), Loop, Count, Transfer);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.LoopHeaderNeedle = IndependentLoopHeaderNeedle(Loop);
		Cell.Packed = IndependentPacked(Loop, Count, Transfer);
		Cell.Limit = CountLimit(Count);
	}
	return Cells;
}
}

namespace
{
	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.LoopDepthGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][LoopDepthGenerator]")
{
	using LoopDepthGeneratorTest::BuildExpectedCells;
	using LoopDepthGeneratorTest::FLoopDepthExpectedCell;
	using LoopDepthGeneratorTest::ForeignCaseId;
	using LoopDepthGeneratorTest::ProbeCaseId;
	using LoopDepthGeneratorTest::ZeroCaseId;
	using AngelscriptTest::Generate::ELoopDepthCount;
	using AngelscriptTest::Generate::ELoopDepthLoop;
	using AngelscriptTest::Generate::ELoopDepthTransfer;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FLoopDepthGenerator;
	using AngelscriptTest::Generate::FLoopDepthParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FLoopDepthExpectedCell> ExpectedCells = BuildExpectedCells();
	FLoopDepthGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-CF-LOOP-DEPTH"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangCfLoopDepthWhileZeroNone"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile = AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("LoopDepthGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("LoopDepthGenerator dump path=%s cases=48 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (48));
	REQUIRE((Cases.Num()) == (48));
	REQUIRE((ExpectedCells.Num()) == (48));

	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FLoopDepthExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Packed));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Packed));
		CHECK(Cases[Index].ExpectedException.IsEmpty());
		CHECK_FALSE(Cases[Index].bLimitedObservation);
	}

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK((OwnedAgain) == (OwnedCase));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangCfLoopDepthWhileZeroNone()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangCfLoopDepthWhileZeroNone()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FLoopDepthParams DefaultParams;
	const FString DefaultSingle = Generator.BuildLoopSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK(DefaultSingle.Contains(TEXT("bool CountCondition(int Index, int Limit, int&inout Counter)")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FLoopDepthParams ProbeParams;
	ProbeParams.Loop = ELoopDepthLoop::For;
	ProbeParams.Count = ELoopDepthCount::Two;
	ProbeParams.Transfer = ELoopDepthTransfer::None;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildLoopSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	CHECK((CountOccurrences(Aggregate, TEXT("bool CountCondition"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("int CountIncrement"))) == (1));
	CHECK((CountOccurrences(Dump, TEXT("bool CountCondition"))) == (1));

	const FString Representative = LoadGold(TEXT("LanguageGenerators/LoopDepthGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	int32 GoldMatches = 0;
	for (const FLoopDepthExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(FString::Printf(TEXT("int Limit = %d;"), Expected.Limit)));
		CHECK(GeneratedBody.Contains(Expected.LoopHeaderNeedle));
		CHECK(GeneratedBody.Contains(
			TEXT("return BodyCount * 100 + ConditionCount * 10 + IncrementCount;")));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
			++GoldMatches;
		}
	}
	CHECK((GoldMatches) == (11));

	FLoopDepthParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildLoopSource(InvalidName).IsEmpty());
	FLoopDepthParams InvalidEnum = DefaultParams;
	InvalidEnum.Loop = static_cast<ELoopDepthLoop>(3);
	CHECK(Generator.BuildLoopSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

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
	CHECK((Generator.GetExpected(ZeroCaseId)) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Packed));

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/LoopDepthGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\LoopDepthGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-CF-LOOP-DEPTH-"))) == (48));
	for (const FLoopDepthExpectedCell& Expected : ExpectedCells)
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
		TEXT("C:/no-such-root/LoopDepthGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("LoopDepthGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestLiveLocalCleanupGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace LiveLocalCleanupGeneratorTest
{
struct FLiveLocalExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString ShapeNeedle;
	FString LocalNeedle;
	FString ExitNeedle;
	int32 Expected = 0;
	bool bFault = false;
	bool bHasLevel2 = false;
	bool bHasLevel3 = false;
};

constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CF-LIVE-LOCAL-CLEANUP-LOOP-NORMAL-ONE-ONE-LF");
constexpr const TCHAR* FaultCaseId = TEXT("LANG-CF-LIVE-LOCAL-CLEANUP-LOOP-EXCEPTION-ONE-ONE-LF");

struct FIndependentTrace
{
	int32 Value = 0;
	bool bReturned = false;
};

FIndependentTrace SimulateNestedScopes(const int32 CurrentLevel, const int32 Depth, const TCHAR* Exit)
{
	FIndependentTrace Result;
	Result.Value += (CurrentLevel + 1) * 100;
	if (CurrentLevel + 1 == Depth)
	{
		if (FCString::Strcmp(Exit, TEXT("RETURN")) == 0)
		{
			Result.Value += 13;
			Result.bReturned = true;
			return Result;
		}
		if (FCString::Strcmp(Exit, TEXT("BREAK")) == 0)
		{
			Result.Value += 7;
		}
		else if (FCString::Strcmp(Exit, TEXT("CONTINUE")) == 0)
		{
			Result.Value += 11;
		}
		else if (FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0)
		{
			Result.Value += 17;
			return Result;
		}
	}
	else
	{
		const FIndependentTrace Nested = SimulateNestedScopes(CurrentLevel + 1, Depth, Exit);
		Result.Value += Nested.Value;
		if (Nested.bReturned)
		{
			Result.bReturned = true;
			return Result;
		}
	}
	Result.Value += (CurrentLevel + 1) * 1000;
	return Result;
}

int32 IndependentExpected(const TCHAR* Exit, const int32 Depth)
{
	if (FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0)
	{
		return 0;
	}
	const FIndependentTrace Nested = SimulateNestedScopes(0, Depth, Exit);
	return Nested.bReturned ? Nested.Value : Nested.Value + 97;
}

FString IndependentShapeNeedle(const TCHAR* Scope)
{
	if (FCString::Strcmp(Scope, TEXT("BRANCH_LOOP")) == 0)
	{
		return TEXT("if (true)");
	}
	if (FCString::Strcmp(Scope, TEXT("NESTED_LOOP")) == 0)
	{
		return TEXT("for (int ShapeLoop = 0; ShapeLoop < 1; ++ShapeLoop)");
	}
	if (FCString::Strcmp(Scope, TEXT("SWITCH_LOOP")) == 0)
	{
		return TEXT("switch (0)");
	}
	return TEXT("for (int Level1 = 0; Level1 < 1; ++Level1)");
}

FString IndependentExitNeedle(const TCHAR* Exit)
{
	if (FCString::Strcmp(Exit, TEXT("BREAK")) == 0)
	{
		return TEXT("Trace += 7;");
	}
	if (FCString::Strcmp(Exit, TEXT("CONTINUE")) == 0)
	{
		return TEXT("Trace += 11;");
	}
	if (FCString::Strcmp(Exit, TEXT("RETURN")) == 0)
	{
		return TEXT("Trace += 13;");
	}
	if (FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0)
	{
		return TEXT("Trace += 1 / ExceptionDivisor;");
	}
	return FString();
}

TArray<FLiveLocalExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kScopes[] = {TEXT("LOOP"), TEXT("BRANCH_LOOP"), TEXT("NESTED_LOOP"), TEXT("SWITCH_LOOP")};
	static const TCHAR* const kExits[] = {TEXT("NORMAL"), TEXT("BREAK"), TEXT("CONTINUE"), TEXT("RETURN"), TEXT("EXCEPTION")};
	static const TCHAR* const kDepths[] = {TEXT("ONE"), TEXT("TWO"), TEXT("THREE")};
	static const TCHAR* const kCounts[] = {TEXT("ONE"), TEXT("TWO")};

	TArray<FLiveLocalExpectedCell> Cells;
	Cells.SetNum(120);
	for (int32 Index = 0; Index < 120; ++Index)
	{
		const TCHAR* const Scope = kScopes[Index / 30];
		const TCHAR* const Exit = kExits[(Index / 6) % 5];
		const TCHAR* const Depth = kDepths[(Index / 2) % 3];
		const TCHAR* const Count = kCounts[Index % 2];
		const int32 DepthValue = ((Index / 2) % 3) + 1;
		FLiveLocalExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-CF-LIVE-LOCAL-CLEANUP-%s-%s-%s-%s-LF"),
			Scope,
			Exit,
			Depth,
			Count);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.ShapeNeedle = IndependentShapeNeedle(Scope);
		Cell.LocalNeedle = FCString::Strcmp(Count, TEXT("TWO")) == 0
			? TEXT("FScopedLifetimeProbe Local_1_2(102);")
			: TEXT("FScopedLifetimeProbe Local_1_1(101);");
		Cell.ExitNeedle = IndependentExitNeedle(Exit);
		Cell.Expected = IndependentExpected(Exit, DepthValue);
		Cell.bFault = FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0;
		Cell.bHasLevel2 = DepthValue >= 2;
		Cell.bHasLevel3 = DepthValue >= 3;
	}
	return Cells;
}

FString ExpectedDeclaration(const FLiveLocalExpectedCell& Cell)
{
	return FString::Printf(TEXT("int %s()"), *Cell.EntryName);
}
}

namespace
{
	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.LiveLocalCleanupGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][LiveLocalCleanupGenerator]")
{
	using LiveLocalCleanupGeneratorTest::BuildExpectedCells;
	using LiveLocalCleanupGeneratorTest::ExpectedDeclaration;
	using LiveLocalCleanupGeneratorTest::FaultCaseId;
	using LiveLocalCleanupGeneratorTest::FLiveLocalExpectedCell;
	using LiveLocalCleanupGeneratorTest::ProbeCaseId;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::ELiveLocalCount;
	using AngelscriptTest::Generate::ELiveLocalDepth;
	using AngelscriptTest::Generate::ELiveLocalExit;
	using AngelscriptTest::Generate::ELiveLocalLineEnding;
	using AngelscriptTest::Generate::ELiveLocalScope;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FLiveLocalCleanupGenerator;
	using AngelscriptTest::Generate::FLiveLocalCleanupParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FLiveLocalExpectedCell> ExpectedCells = BuildExpectedCells();
	FLiveLocalCleanupGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-CF-LIVE-LOCAL-CLEANUP"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangCfLiveLocalCleanupLoopNormalOneOneLf"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("LiveLocalCleanupGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("LiveLocalCleanupGenerator dump path=%s cases=120 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (120));
	REQUIRE((Cases.Num()) == (120));
	REQUIRE((ExpectedCells.Num()) == (120));

	int32 FaultCount = 0;
	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FLiveLocalExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (ExpectedDeclaration(Expected)));
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("BeginNativeScriptLifecycle")));
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("EndNativeScriptLifecycle")));
		CHECK_FALSE(Cases[Index].bLimitedObservation);
		if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedException) == (FString(TEXT("Divide by zero"))));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
		}
		else
		{
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Cases[Index].ExpectedException.IsEmpty());
		}
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
	}
	CHECK((FaultCount) == (24));
	CHECK((RejectCount) == (0));

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK((OwnedAgain) == (OwnedCase));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangCfLiveLocalCleanupLoopNormalOneOneLf()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangCfLiveLocalCleanupLoopNormalOneOneLf()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));
	CHECK_FALSE(OwnedCase.Contains(TEXT("\r")));
	CHECK((CountOccurrences(Aggregate, TEXT("struct FScopedLifetimeProbe"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("int Recovery()"))) == (1));
	CHECK((CountOccurrences(Dump, TEXT("struct FScopedLifetimeProbe"))) == (1));
	CHECK((CountOccurrences(Dump, TEXT("int Recovery()"))) == (1));

	FLiveLocalCleanupParams DefaultParams;
	const FString DefaultSingle = Generator.BuildLiveLocalSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));
	CHECK(DefaultSingle.Contains(TEXT("int Recovery()")));

	FLiveLocalCleanupParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildLiveLocalSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	FLiveLocalCleanupParams CrlfParams = DefaultParams;
	CrlfParams.LineEnding = ELiveLocalLineEnding::Crlf;
	const FString CrlfSource = Generator.BuildLiveLocalSource(CrlfParams);
	CHECK(CrlfSource.Contains(TEXT("\r\n")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/LiveLocalCleanupGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FLiveLocalExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.ShapeNeedle));
		CHECK(GeneratedBody.Contains(Expected.LocalNeedle));
		CHECK(GeneratedBody.Contains(TEXT("return Trace + 97;")));
		if (Expected.ExitNeedle.Len() > 0)
		{
			CHECK(GeneratedBody.Contains(Expected.ExitNeedle));
		}
		else
		{
			CHECK_FALSE(GeneratedBody.Contains(TEXT("Trace += 7;")));
			CHECK_FALSE(GeneratedBody.Contains(TEXT("Trace += 11;")));
			CHECK_FALSE(GeneratedBody.Contains(TEXT("Trace += 13;")));
			CHECK_FALSE(GeneratedBody.Contains(TEXT("ExceptionDivisor")));
		}
		if (Expected.bHasLevel2)
		{
			CHECK(GeneratedBody.Contains(TEXT("for (int Level2 = 0; Level2 < 1; ++Level2)")));
		}
		else
		{
			CHECK_FALSE(GeneratedBody.Contains(TEXT("for (int Level2 = 0;")));
		}
		if (Expected.bHasLevel3)
		{
			CHECK(GeneratedBody.Contains(TEXT("for (int Level3 = 0; Level3 < 1; ++Level3)")));
		}
		else
		{
			CHECK_FALSE(GeneratedBody.Contains(TEXT("for (int Level3 = 0;")));
		}
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FLiveLocalCleanupParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildLiveLocalSource(InvalidName).IsEmpty());
	FLiveLocalCleanupParams InvalidScope = DefaultParams;
	InvalidScope.Scope = static_cast<ELiveLocalScope>(4);
	CHECK(Generator.BuildLiveLocalSource(InvalidScope).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK((Generator.GetExpected(FaultCaseId)) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Expected));

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/LiveLocalCleanupGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\LiveLocalCleanupGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-CF-LIVE-LOCAL-CLEANUP-"))) == (120));
	CHECK((CountOccurrences(Dump, TEXT("// Outcome: RuntimeException"))) == (24));
	for (const FLiveLocalExpectedCell& Expected : ExpectedCells)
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
		TEXT("C:/no-such-root/LiveLocalCleanupGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("LiveLocalCleanupGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

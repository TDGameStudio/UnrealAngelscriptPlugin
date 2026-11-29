#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpComparisonOverloadGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	struct FExpectedCell
	{
		FString CaseId;
		FString EntryName;
		FString OperatorNeedle;
		FString LeftNeedle;
		FString RightNeedle;
		int32 Expected = 0;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-COMPARISON-OVERLOAD-LESS-LESS-LEFT_RIGHT-MUTABLE");
	static constexpr const TCHAR* ZeroCaseId =
		TEXT("LANG-OP-COMPARISON-OVERLOAD-LESS-EQUAL-LEFT_RIGHT-MUTABLE");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-OP-ASSIGNMENT-LOCAL-ASSIGN_INT");

	static void IndependentValues(const TCHAR* Relation, int32& OutLeft, int32& OutRight)
	{
		if (FCString::Strcmp(Relation, TEXT("LESS")) == 0)
		{
			OutLeft = 1;
			OutRight = 2;
			return;
		}
		if (FCString::Strcmp(Relation, TEXT("EQUAL")) == 0)
		{
			OutLeft = 2;
			OutRight = 2;
			return;
		}
		if (FCString::Strcmp(Relation, TEXT("GREATER")) == 0)
		{
			OutLeft = 3;
			OutRight = 2;
			return;
		}
		OutLeft = -4;
		OutRight = 5;
	}

	static int32 IndependentExpected(const TCHAR* Operator, const TCHAR* Relation, const TCHAR* Order)
	{
		int32 Left = 0;
		int32 Right = 0;
		IndependentValues(Relation, Left, Right);
		if (FCString::Strcmp(Order, TEXT("RIGHT_LEFT")) == 0)
		{
			const int32 Swap = Left;
			Left = Right;
			Right = Swap;
		}
		if (FCString::Strcmp(Operator, TEXT("LESS")) == 0)
		{
			return Left < Right ? 1 : 0;
		}
		if (FCString::Strcmp(Operator, TEXT("LESS_EQUAL")) == 0)
		{
			return Left <= Right ? 1 : 0;
		}
		if (FCString::Strcmp(Operator, TEXT("GREATER")) == 0)
		{
			return Left > Right ? 1 : 0;
		}
		if (FCString::Strcmp(Operator, TEXT("GREATER_EQUAL")) == 0)
		{
			return Left >= Right ? 1 : 0;
		}
		if (FCString::Strcmp(Operator, TEXT("EQUAL")) == 0)
		{
			return Left == Right ? 1 : 0;
		}
		return Left != Right ? 1 : 0;
	}

	static FString IndependentOperatorNeedle(const TCHAR* Operator)
	{
		if (FCString::Strcmp(Operator, TEXT("LESS")) == 0)
		{
			return TEXT(" < ");
		}
		if (FCString::Strcmp(Operator, TEXT("LESS_EQUAL")) == 0)
		{
			return TEXT(" <= ");
		}
		if (FCString::Strcmp(Operator, TEXT("GREATER")) == 0)
		{
			return TEXT(" > ");
		}
		if (FCString::Strcmp(Operator, TEXT("GREATER_EQUAL")) == 0)
		{
			return TEXT(" >= ");
		}
		if (FCString::Strcmp(Operator, TEXT("EQUAL")) == 0)
		{
			return TEXT(" == ");
		}
		return TEXT(" != ");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kOperators[] = {
			TEXT("LESS"), TEXT("LESS_EQUAL"), TEXT("GREATER"), TEXT("GREATER_EQUAL"), TEXT("EQUAL"), TEXT("NOT_EQUAL")};
		static const TCHAR* const kRelations[] = {TEXT("LESS"), TEXT("EQUAL"), TEXT("GREATER"), TEXT("UNEQUAL")};
		static const TCHAR* const kOrders[] = {TEXT("LEFT_RIGHT"), TEXT("RIGHT_LEFT")};
		static const TCHAR* const kReceivers[] = {TEXT("MUTABLE"), TEXT("CONST")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(96);
		for (int32 Index = 0; Index < 96; ++Index)
		{
			const TCHAR* const Operator = kOperators[Index / 16];
			const TCHAR* const Relation = kRelations[(Index / 4) % 4];
			const TCHAR* const Order = kOrders[(Index / 2) % 2];
			const TCHAR* const Receiver = kReceivers[Index % 2];
			int32 Left = 0;
			int32 Right = 0;
			IndependentValues(Relation, Left, Right);
			const bool bLeftConst = FCString::Strcmp(Receiver, TEXT("CONST")) == 0
				&& FCString::Strcmp(Order, TEXT("LEFT_RIGHT")) == 0;
			const bool bRightConst = FCString::Strcmp(Receiver, TEXT("CONST")) == 0
				&& FCString::Strcmp(Order, TEXT("RIGHT_LEFT")) == 0;
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-COMPARISON-OVERLOAD-%s-%s-%s-%s"), Operator, Relation, Order, Receiver);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.OperatorNeedle = IndependentOperatorNeedle(Operator);
			Cell.LeftNeedle = FString::Printf(
				TEXT("%sFOverloadedComparisonValue Left(%d);"),
				bLeftConst ? TEXT("const ") : TEXT(""),
				Left);
			Cell.RightNeedle = FString::Printf(
				TEXT("%sFOverloadedComparisonValue Right(%d);"),
				bRightConst ? TEXT("const ") : TEXT(""),
				Right);
			Cell.Expected = IndependentExpected(Operator, Relation, Order);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpComparisonOverloadGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpComparisonOverloadGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpComparisonOverloadOperator;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpComparisonOverloadGenerator;
	using AngelscriptTest::Generate::FOpComparisonOverloadParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpComparisonOverloadGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-COMPARISON-OVERLOAD"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpComparisonOverloadLessLessLeftRightMutable"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpComparisonOverloadGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpComparisonOverloadGenerator dump path=%s cases=96 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (96));
	REQUIRE((Cases.Num()) == (96));
	REQUIRE((ExpectedCells.Num()) == (96));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK((CountOccurrences(Aggregate, TEXT("struct FOverloadedComparisonValue"))) == (1));

	int32 RejectCount = 0;
	int32 ZeroCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		if (Expected.Expected == 0)
		{
			++ZeroCount;
		}
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
	}
	CHECK((RejectCount) == (0));
	CHECK(ZeroCount > 0);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpComparisonOverloadGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.OperatorNeedle));
		CHECK(GeneratedBody.Contains(Expected.LeftNeedle));
		CHECK(GeneratedBody.Contains(Expected.RightNeedle));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FOpComparisonOverloadParams DefaultParams;
	CHECK(Generator.BuildOverloadedComparisonSource(DefaultParams).Contains(TEXT("int Entry()")));
	FOpComparisonOverloadParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildOverloadedComparisonSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildOverloadedComparisonSource(ProbeParams).IsEmpty());
	FOpComparisonOverloadParams InvalidEnum = DefaultParams;
	InvalidEnum.Operator = static_cast<EOpComparisonOverloadOperator>(6);
	CHECK(Generator.BuildOverloadedComparisonSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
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

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-COMPARISON-OVERLOAD-"))) == (96));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpComparisonOverloadGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpComparisonOverloadGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

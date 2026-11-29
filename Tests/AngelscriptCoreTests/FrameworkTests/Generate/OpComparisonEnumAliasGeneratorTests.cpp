#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpComparisonEnumAliasGenerator.h"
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
		FString OperandNeedle;
		int32 Expected = 0;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-COMPARISON-ENUM-ALIAS-ENUM-LESS-EQUAL_ZERO-LEFT_RIGHT");
	static constexpr const TCHAR* ZeroCaseId =
		TEXT("LANG-OP-COMPARISON-ENUM-ALIAS-ENUM-LESS-EQUAL_ZERO-LEFT_RIGHT");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-OP-ASSIGNMENT-LOCAL-ASSIGN_INT");

	static void IndependentValues(const TCHAR* Pair, int32& OutLeft, int32& OutRight)
	{
		if (FCString::Strcmp(Pair, TEXT("EQUAL_ZERO")) == 0)
		{
			OutLeft = 0;
			OutRight = 0;
			return;
		}
		if (FCString::Strcmp(Pair, TEXT("EQUAL_NAMED")) == 0)
		{
			OutLeft = 1;
			OutRight = 1;
			return;
		}
		if (FCString::Strcmp(Pair, TEXT("BELOW_ADJACENT")) == 0)
		{
			OutLeft = -1;
			OutRight = 0;
			return;
		}
		if (FCString::Strcmp(Pair, TEXT("ABOVE_ADJACENT")) == 0)
		{
			OutLeft = 1;
			OutRight = 0;
			return;
		}
		if (FCString::Strcmp(Pair, TEXT("MINIMUM_BOUNDARY")) == 0)
		{
			OutLeft = -128;
			OutRight = -1;
			return;
		}
		OutLeft = 127;
		OutRight = 1;
	}

	static int32 IndependentExpected(const TCHAR* Operator, const TCHAR* Pair, const TCHAR* Order)
	{
		int32 Left = 0;
		int32 Right = 0;
		IndependentValues(Pair, Left, Right);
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
			return TEXT(") < ");
		}
		if (FCString::Strcmp(Operator, TEXT("LESS_EQUAL")) == 0)
		{
			return TEXT(") <= ");
		}
		if (FCString::Strcmp(Operator, TEXT("GREATER")) == 0)
		{
			return TEXT(") > ");
		}
		if (FCString::Strcmp(Operator, TEXT("GREATER_EQUAL")) == 0)
		{
			return TEXT(") >= ");
		}
		if (FCString::Strcmp(Operator, TEXT("EQUAL")) == 0)
		{
			return TEXT(") == ");
		}
		return TEXT(") != ");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kFamilies[] = {TEXT("ENUM"), TEXT("ALIAS")};
		static const TCHAR* const kOperators[] = {
			TEXT("LESS"), TEXT("LESS_EQUAL"), TEXT("GREATER"), TEXT("GREATER_EQUAL"), TEXT("EQUAL"), TEXT("NOT_EQUAL")};
		static const TCHAR* const kPairs[] = {
			TEXT("EQUAL_ZERO"),
			TEXT("EQUAL_NAMED"),
			TEXT("BELOW_ADJACENT"),
			TEXT("ABOVE_ADJACENT"),
			TEXT("MINIMUM_BOUNDARY"),
			TEXT("MAXIMUM_BOUNDARY")};
		static const TCHAR* const kOrders[] = {TEXT("LEFT_RIGHT"), TEXT("RIGHT_LEFT")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(144);
		for (int32 Index = 0; Index < 144; ++Index)
		{
			const TCHAR* const Family = kFamilies[Index / 72];
			const TCHAR* const Operator = kOperators[(Index / 12) % 6];
			const TCHAR* const Pair = kPairs[(Index / 2) % 6];
			const TCHAR* const Order = kOrders[Index % 2];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-COMPARISON-ENUM-ALIAS-%s-%s-%s-%s"), Family, Operator, Pair, Order);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.OperatorNeedle = IndependentOperatorNeedle(Operator);
			Cell.OperandNeedle = FCString::Strcmp(Family, TEXT("ENUM")) == 0
				? TEXT("TraceEnumOperand")
				: TEXT("TraceAliasOperand");
			Cell.Expected = IndependentExpected(Operator, Pair, Order);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpComparisonEnumAliasGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpComparisonEnumAliasGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpComparisonEnumAliasFamily;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpComparisonEnumAliasGenerator;
	using AngelscriptTest::Generate::FOpComparisonEnumAliasParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpComparisonEnumAliasGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-COMPARISON-ENUM-ALIAS"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpComparisonEnumAliasEnumLessEqualZeroLeftRight"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpComparisonEnumAliasGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpComparisonEnumAliasGenerator dump path=%s cases=144 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (144));
	REQUIRE((Cases.Num()) == (144));
	REQUIRE((ExpectedCells.Num()) == (144));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK((CountOccurrences(Aggregate, TEXT("enum EComparisonEnum"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("TraceEnumOperand(int Marker"))) == (1));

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
		CHECK_FALSE(Cases[Index].bLimitedObservation);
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
		LoadGold(TEXT("LanguageGenerators/OpComparisonEnumAliasGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.OperatorNeedle));
		CHECK(GeneratedBody.Contains(Expected.OperandNeedle));
		CHECK(GeneratedBody.Contains(TEXT("return Result ? 1 : 0;")));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FOpComparisonEnumAliasParams DefaultParams;
	CHECK(Generator.BuildIntegralComparisonSource(DefaultParams).Contains(TEXT("int Entry()")));
	FOpComparisonEnumAliasParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildIntegralComparisonSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildIntegralComparisonSource(ProbeParams).IsEmpty());
	FOpComparisonEnumAliasParams InvalidEnum = DefaultParams;
	InvalidEnum.Family = static_cast<EOpComparisonEnumAliasFamily>(2);
	CHECK(Generator.BuildIntegralComparisonSource(InvalidEnum).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-COMPARISON-ENUM-ALIAS-"))) == (144));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpComparisonEnumAliasGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpComparisonEnumAliasGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

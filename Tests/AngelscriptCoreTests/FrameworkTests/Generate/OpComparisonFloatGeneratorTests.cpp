#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpComparisonFloatGenerator.h"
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
		FString TypeNeedle;
		FString ValueNeedle;
		int32 Expected = 0;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-COMPARISON-FLOAT-FLOAT32-LESS-NEGATIVE_ZERO-LEFT_RIGHT");
	static constexpr const TCHAR* ZeroCaseId =
		TEXT("LANG-OP-COMPARISON-FLOAT-FLOAT32-LESS-NEGATIVE_ZERO-LEFT_RIGHT");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-OP-ASSIGNMENT-LOCAL-ASSIGN_INT");

	static int32 IndependentRelation(const TCHAR* Value)
	{
		if (FCString::Strcmp(Value, TEXT("NAN")) == 0)
		{
			return 3;
		}
		if (FCString::Strcmp(Value, TEXT("POSITIVE_INFINITY")) == 0
			|| FCString::Strcmp(Value, TEXT("MAXIMUM")) == 0)
		{
			return 2;
		}
		if (FCString::Strcmp(Value, TEXT("NEGATIVE_INFINITY")) == 0
			|| FCString::Strcmp(Value, TEXT("MINIMUM")) == 0)
		{
			return 0;
		}
		return 1;
	}

	static int32 IndependentExpected(const TCHAR* Operator, const TCHAR* Value, const TCHAR* Order)
	{
		int32 Relation = IndependentRelation(Value);
		if (FCString::Strcmp(Order, TEXT("RIGHT_LEFT")) == 0)
		{
			if (Relation == 0)
			{
				Relation = 2;
			}
			else if (Relation == 2)
			{
				Relation = 0;
			}
		}
		if (Relation == 3)
		{
			return (FCString::Strcmp(Operator, TEXT("GREATER")) == 0
				|| FCString::Strcmp(Operator, TEXT("GREATER_EQUAL")) == 0
				|| FCString::Strcmp(Operator, TEXT("NOT_EQUAL")) == 0)
				? 1
				: 0;
		}
		if (FCString::Strcmp(Operator, TEXT("LESS")) == 0)
		{
			return Relation == 0 ? 1 : 0;
		}
		if (FCString::Strcmp(Operator, TEXT("LESS_EQUAL")) == 0)
		{
			return Relation <= 1 ? 1 : 0;
		}
		if (FCString::Strcmp(Operator, TEXT("GREATER")) == 0)
		{
			return Relation == 2 ? 1 : 0;
		}
		if (FCString::Strcmp(Operator, TEXT("GREATER_EQUAL")) == 0)
		{
			return Relation >= 1 ? 1 : 0;
		}
		if (FCString::Strcmp(Operator, TEXT("EQUAL")) == 0)
		{
			return Relation == 1 ? 1 : 0;
		}
		return Relation != 1 ? 1 : 0;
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

	static FString IndependentValueNeedle(const TCHAR* Type, const TCHAR* Value)
	{
		const bool b32 = FCString::Strcmp(Type, TEXT("FLOAT32")) == 0;
		if (FCString::Strcmp(Value, TEXT("NEGATIVE_ZERO")) == 0)
		{
			return b32 ? TEXT("-0.0f") : TEXT("-0.0");
		}
		if (FCString::Strcmp(Value, TEXT("NAN")) == 0)
		{
			return b32 ? TEXT("0.0f / 0.0f") : TEXT("0.0 / 0.0");
		}
		if (FCString::Strcmp(Value, TEXT("POSITIVE_INFINITY")) == 0)
		{
			return b32 ? TEXT("1.0f / 0.0f") : TEXT("1.0 / 0.0");
		}
		if (FCString::Strcmp(Value, TEXT("NEGATIVE_INFINITY")) == 0)
		{
			return b32 ? TEXT("-1.0f / 0.0f") : TEXT("-1.0 / 0.0");
		}
		if (FCString::Strcmp(Value, TEXT("MINIMUM")) == 0)
		{
			return b32 ? TEXT("-3.402823466e+38f") : TEXT("-1.7976931348623157e+308");
		}
		if (FCString::Strcmp(Value, TEXT("MAXIMUM")) == 0)
		{
			return b32 ? TEXT("3.402823466e+38f") : TEXT("1.7976931348623157e+308");
		}
		if (FCString::Strcmp(Value, TEXT("EQUAL_PAIR")) == 0)
		{
			return b32 ? TEXT("13.25f") : TEXT("13.25");
		}
		return b32 ? TEXT("0.0f") : TEXT("0.0");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kTypes[] = {TEXT("FLOAT32"), TEXT("FLOAT64")};
		static const TCHAR* const kOperators[] = {
			TEXT("LESS"), TEXT("LESS_EQUAL"), TEXT("GREATER"), TEXT("GREATER_EQUAL"), TEXT("EQUAL"), TEXT("NOT_EQUAL")};
		static const TCHAR* const kValues[] = {
			TEXT("NEGATIVE_ZERO"),
			TEXT("POSITIVE_ZERO"),
			TEXT("NAN"),
			TEXT("POSITIVE_INFINITY"),
			TEXT("NEGATIVE_INFINITY"),
			TEXT("MINIMUM"),
			TEXT("MAXIMUM"),
			TEXT("EQUAL_PAIR")};
		static const TCHAR* const kOrders[] = {TEXT("LEFT_RIGHT"), TEXT("RIGHT_LEFT")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(192);
		for (int32 Index = 0; Index < 192; ++Index)
		{
			const TCHAR* const Type = kTypes[Index / 96];
			const TCHAR* const Operator = kOperators[(Index / 16) % 6];
			const TCHAR* const Value = kValues[(Index / 2) % 8];
			const TCHAR* const Order = kOrders[Index % 2];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-COMPARISON-FLOAT-%s-%s-%s-%s"), Type, Operator, Value, Order);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.OperatorNeedle = IndependentOperatorNeedle(Operator);
			Cell.TypeNeedle = FCString::Strcmp(Type, TEXT("FLOAT32")) == 0 ? TEXT("float32") : TEXT("float64");
			Cell.ValueNeedle = IndependentValueNeedle(Type, Value);
			Cell.Expected = IndependentExpected(Operator, Value, Order);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpComparisonFloatGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpComparisonFloatGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpComparisonFloatType;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpComparisonFloatGenerator;
	using AngelscriptTest::Generate::FOpComparisonFloatParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpComparisonFloatGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-COMPARISON-FLOAT"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpComparisonFloatFloat32LessNegativeZeroLeftRight"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpComparisonFloatGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpComparisonFloatGenerator dump path=%s cases=192 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (192));
	REQUIRE((Cases.Num()) == (192));
	REQUIRE((ExpectedCells.Num()) == (192));
	CHECK((RepeatAggregate) == (Aggregate));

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
		LoadGold(TEXT("LanguageGenerators/OpComparisonFloatGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.OperatorNeedle));
		CHECK(GeneratedBody.Contains(Expected.TypeNeedle));
		CHECK(GeneratedBody.Contains(Expected.ValueNeedle));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FOpComparisonFloatParams DefaultParams;
	CHECK(Generator.BuildFloatComparisonSource(DefaultParams).Contains(TEXT("int Entry()")));
	FOpComparisonFloatParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildFloatComparisonSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildFloatComparisonSource(ProbeParams).IsEmpty());
	FOpComparisonFloatParams InvalidEnum = DefaultParams;
	InvalidEnum.Type = static_cast<EOpComparisonFloatType>(2);
	CHECK(Generator.BuildFloatComparisonSource(InvalidEnum).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-COMPARISON-FLOAT-"))) == (192));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpComparisonFloatGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpComparisonFloatGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

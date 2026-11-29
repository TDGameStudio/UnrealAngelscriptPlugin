#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpNumericBinaryGenerator.h"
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
		FString LeftNeedle;
		FString RightNeedle;
		FString OpNeedle;
		int32 Expected = 0;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-OP-NUMERIC-BINARY-INT-ADD-INT-ZERO");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL-LITERAL-TRUE");
	static constexpr int32 TypeCount = 10;
	static constexpr int32 OperatorCount = 11;
	static constexpr int32 ValueCount = 5;
	static constexpr int32 CellCount = 5500;

	static const TCHAR* TypeToken(const int32 Index)
	{
		static const TCHAR* const kTokens[] = {
			TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"),
			TEXT("UINT8"), TEXT("UINT16"), TEXT("UINT"), TEXT("UINT64"),
			TEXT("FLOAT32"), TEXT("FLOAT64")};
		return kTokens[Index];
	}

	static const TCHAR* TypeName(const int32 Index)
	{
		static const TCHAR* const kNames[] = {
			TEXT("int8"), TEXT("int16"), TEXT("int"), TEXT("int64"),
			TEXT("uint8"), TEXT("uint16"), TEXT("uint"), TEXT("uint64"),
			TEXT("float32"), TEXT("float64")};
		return kNames[Index];
	}

	static const TCHAR* OperatorToken(const int32 Index)
	{
		static const TCHAR* const kTokens[] = {
			TEXT("ADD"), TEXT("SUBTRACT"), TEXT("MULTIPLY"), TEXT("DIVIDE"), TEXT("MODULO"),
			TEXT("LESS"), TEXT("LESS_EQUAL"), TEXT("GREATER"), TEXT("GREATER_EQUAL"), TEXT("EQUAL"), TEXT("NOT_EQUAL")};
		return kTokens[Index];
	}

	static const TCHAR* OperatorText(const int32 Index)
	{
		static const TCHAR* const kText[] = {
			TEXT("+"), TEXT("-"), TEXT("*"), TEXT("/"), TEXT("%"),
			TEXT("<"), TEXT("<="), TEXT(">"), TEXT(">="), TEXT("=="), TEXT("!=")};
		return kText[Index];
	}

	static const TCHAR* ValueToken(const int32 Index)
	{
		static const TCHAR* const kTokens[] = {
			TEXT("ZERO"), TEXT("ONE"), TEXT("NEGATIVE"), TEXT("NEAR_MIN"), TEXT("NEAR_MAX")};
		return kTokens[Index];
	}

	static bool IsComparison(const int32 OperatorIndex)
	{
		return OperatorIndex >= 5;
	}

	static bool IsSigned(const int32 TypeIndex)
	{
		return TypeIndex <= 3;
	}

	static bool IsFloat32(const int32 TypeIndex)
	{
		return TypeIndex == 8;
	}

	static bool IsFloat64(const int32 TypeIndex)
	{
		return TypeIndex == 9;
	}

	static bool IsWide(const int32 TypeIndex)
	{
		return TypeIndex == 3 || TypeIndex == 7 || TypeIndex == 9;
	}

	static int32 IndependentMarker(const int32 Left, const int32 Operator, const int32 Right)
	{
		if (IsComparison(Operator))
		{
			return 107;
		}
		if (IsFloat64(Left) || IsFloat64(Right))
		{
			return 106;
		}
		if (IsFloat32(Left) || IsFloat32(Right))
		{
			return 105;
		}
		const bool bWide = IsWide(Left) || IsWide(Right);
		const bool bSigned = IsSigned(Left) || IsSigned(Right);
		if (bWide)
		{
			return bSigned ? 103 : 104;
		}
		return bSigned ? 101 : 102;
	}

	static const TCHAR* PartitionLiteral(const int32 TypeIndex, const int32 ValueIndex)
	{
		if (IsFloat32(TypeIndex) || IsFloat64(TypeIndex))
		{
			if (ValueIndex == 0)
			{
				return TEXT("0.0");
			}
			if (ValueIndex == 1)
			{
				return TEXT("1.0");
			}
			if (ValueIndex == 2)
			{
				return TEXT("-3.0");
			}
			return IsFloat32(TypeIndex)
				? (ValueIndex == 3 ? TEXT("-1.70141173e38") : TEXT("1.70141173e38"))
				: (ValueIndex == 3 ? TEXT("-8.988465674311579e307") : TEXT("8.988465674311579e307"));
		}
		if (IsSigned(TypeIndex))
		{
			if (ValueIndex == 0)
			{
				return TEXT("0");
			}
			if (ValueIndex == 1)
			{
				return TEXT("1");
			}
			if (ValueIndex == 2)
			{
				return TEXT("-3");
			}
			if (ValueIndex == 3)
			{
				if (TypeIndex == 0)
				{
					return TEXT("-127");
				}
				if (TypeIndex == 1)
				{
					return TEXT("-32767");
				}
				if (TypeIndex == 3)
				{
					return TEXT("-9223372036854775807");
				}
				return TEXT("-2147483647");
			}
			if (TypeIndex == 0)
			{
				return TEXT("126");
			}
			if (TypeIndex == 1)
			{
				return TEXT("32766");
			}
			if (TypeIndex == 3)
			{
				return TEXT("9223372036854775806");
			}
			return TEXT("2147483646");
		}
		if (ValueIndex == 0)
		{
			return TEXT("0");
		}
		if (ValueIndex == 1 || ValueIndex == 3)
		{
			return TEXT("1");
		}
		if (ValueIndex == 2)
		{
			if (TypeIndex == 4)
			{
				return TEXT("253");
			}
			if (TypeIndex == 5)
			{
				return TEXT("65533");
			}
			if (TypeIndex == 7)
			{
				return TEXT("18446744073709551613");
			}
			return TEXT("4294967293");
		}
		if (TypeIndex == 4)
		{
			return TEXT("254");
		}
		if (TypeIndex == 5)
		{
			return TEXT("65534");
		}
		if (TypeIndex == 7)
		{
			return TEXT("18446744073709551614");
		}
		return TEXT("4294967294");
	}

	static const TCHAR* RightLiteral(const int32 TypeIndex, const int32 OperatorIndex, const int32 ValueIndex)
	{
		if (IsComparison(OperatorIndex))
		{
			return PartitionLiteral(TypeIndex, ValueIndex);
		}
		const bool bNear = ValueIndex == 3 || ValueIndex == 4;
		const bool bFloat = IsFloat32(TypeIndex) || IsFloat64(TypeIndex);
		if (OperatorIndex == 2 || OperatorIndex == 3)
		{
			return bFloat ? (bNear ? TEXT("1.0") : TEXT("2.0")) : (bNear ? TEXT("1") : TEXT("2"));
		}
		if (OperatorIndex == 4)
		{
			return bFloat ? TEXT("2.0") : TEXT("2");
		}
		return bFloat ? TEXT("1.0") : TEXT("1");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		TArray<FExpectedCell> Cells;
		Cells.SetNum(CellCount);
		for (int32 Index = 0; Index < CellCount; ++Index)
		{
			const int32 Left = Index / (OperatorCount * TypeCount * ValueCount);
			const int32 Operator = (Index / (TypeCount * ValueCount)) % OperatorCount;
			const int32 Right = (Index / ValueCount) % TypeCount;
			const int32 Value = Index % ValueCount;
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-NUMERIC-BINARY-%s-%s-%s-%s"),
				TypeToken(Left),
				OperatorToken(Operator),
				TypeToken(Right),
				ValueToken(Value));
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.LeftNeedle = FString::Printf(
				TEXT("%s Left = %s(%s);"),
				TypeName(Left),
				TypeName(Left),
				PartitionLiteral(Left, Value));
			Cell.RightNeedle = FString::Printf(
				TEXT("%s Right = %s(%s);"),
				TypeName(Right),
				TypeName(Right),
				RightLiteral(Right, Operator, Value));
			Cell.OpNeedle = FString::Printf(TEXT("ObserveNumericType(Left %s Right)"), OperatorText(Operator));
			Cell.Expected = IndependentMarker(Left, Operator, Right);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpNumericBinaryGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpNumericBinaryGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpNumericBinaryOperator;
	using AngelscriptTest::Generate::EOpNumericBinaryType;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpNumericBinaryGenerator;
	using AngelscriptTest::Generate::FOpNumericBinaryParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpNumericBinaryGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-NUMERIC-BINARY"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpNumericBinaryIntAddIntZero"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpNumericBinaryGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpNumericBinaryGenerator dump path=%s cases=5500 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (5500));
	REQUIRE((Cases.Num()) == (5500));
	REQUIRE((ExpectedCells.Num()) == (5500));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpNumericBinaryGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	using namespace AngelscriptTest::Generate::TestSupport;
	const TMap<FStringView, FStringView> AggregateIndex = IndexEntryFunctions(Aggregate);
	const TMap<FStringView, FStringView> RepresentativeIndex = IndexEntryFunctions(Representative);

	int32 GoldMatches = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		CHECK(Cases[Index].ExpectedException.IsEmpty());
		CHECK(Cases[Index].bLimitedObservation);
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("full-width")));

		const FStringView* GeneratedBody = AggregateIndex.Find(FStringView(Expected.EntryName));
		REQUIRE(GeneratedBody != nullptr);
		CHECK(ViewContains(*GeneratedBody, Expected.LeftNeedle));
		CHECK(ViewContains(*GeneratedBody, Expected.RightNeedle));
		CHECK(ViewContains(*GeneratedBody, Expected.OpNeedle));
		if (const FStringView* GoldBody = RepresentativeIndex.Find(FStringView(Expected.EntryName)))
		{
			CHECK((*GeneratedBody) == (*GoldBody));
			++GoldMatches;
		}
	}
	CHECK(GoldMatches > 0);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (OwnedCase));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangOpNumericBinaryIntAddIntZero()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangOpNumericBinaryIntAddIntZero()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));
	CHECK((CountOccurrences(Aggregate, TEXT("int ObserveNumericType(int Value)"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("int ObserveNumericType(bool Value)"))) == (1));

	FOpNumericBinaryParams DefaultParams;
	const FString DefaultSingle = Generator.BuildNumericBinarySource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));
	FOpNumericBinaryParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildNumericBinarySource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildNumericBinarySource(ProbeParams).IsEmpty());
	FOpNumericBinaryParams InvalidEnum = DefaultParams;
	InvalidEnum.LeftType = static_cast<EOpNumericBinaryType>(10);
	CHECK(Generator.BuildNumericBinarySource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Expected));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-NUMERIC-BINARY-"))) == (5500));
	const TSet<FStringView> DumpCaseIds = IndexDumpCaseComments(Dump);
	const TMap<FStringView, FStringView> DumpIndex = IndexEntryFunctions(Dump);
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(DumpCaseIds.Contains(FStringView(Expected.CaseId)));
		const FStringView* DumpBody = DumpIndex.Find(FStringView(Expected.EntryName));
		const FStringView* AggregateBody = AggregateIndex.Find(FStringView(Expected.EntryName));
		REQUIRE(DumpBody != nullptr);
		REQUIRE(AggregateBody != nullptr);
		CHECK((*DumpBody) == (*AggregateBody));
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
		TEXT("C:/no-such-root/OpNumericBinaryGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpNumericBinaryGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

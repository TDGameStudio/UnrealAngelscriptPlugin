#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpPowerFractionalExponentGenerator.h"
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
		FString ShapeNeedle;
		FString BaseNeedle;
		FString ExponentNeedle;
		int32 Expected = 0;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-POWER-FRACTIONAL-EXPONENT-INT-FLOAT32-CONSTANT-FRACTIONAL_EXPONENT");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-OP-NUMERIC-BINARY-INT-ADD-INT-ZERO");

	static const TCHAR* BaseToken(const int32 Index)
	{
		static const TCHAR* const kTokens[] = {
			TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"),
			TEXT("UINT8"), TEXT("UINT16"), TEXT("UINT"), TEXT("UINT64"),
			TEXT("FLOAT32"), TEXT("FLOAT64")};
		return kTokens[Index];
	}

	static const TCHAR* BaseName(const int32 Index)
	{
		static const TCHAR* const kNames[] = {
			TEXT("int8"), TEXT("int16"), TEXT("int"), TEXT("int64"),
			TEXT("uint8"), TEXT("uint16"), TEXT("uint"), TEXT("uint64"),
			TEXT("float32"), TEXT("float64")};
		return kNames[Index];
	}

	static const TCHAR* ExponentToken(const int32 Index)
	{
		return Index == 0 ? TEXT("FLOAT32") : TEXT("FLOAT64");
	}

	static const TCHAR* ExponentName(const int32 Index)
	{
		return Index == 0 ? TEXT("float32") : TEXT("float64");
	}

	static const TCHAR* ShapeToken(const int32 Index)
	{
		static const TCHAR* const kTokens[] = {
			TEXT("CONSTANT"), TEXT("MUTABLE_LVALUE"), TEXT("CONST_LVALUE"), TEXT("FUNCTION_RETURN")};
		return kTokens[Index];
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		TArray<FExpectedCell> Cells;
		Cells.SetNum(80);
		for (int32 Index = 0; Index < 80; ++Index)
		{
			const int32 Base = Index / 8;
			const int32 Exponent = (Index / 4) % 2;
			const int32 Shape = Index % 4;
			const bool bFloatBase = Base >= 8;
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-POWER-FRACTIONAL-EXPONENT-%s-%s-%s-FRACTIONAL_EXPONENT"),
				BaseToken(Base),
				ExponentToken(Exponent),
				ShapeToken(Shape));
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.BaseNeedle = FString::Printf(TEXT("%s(%s)"), BaseName(Base), bFloatBase ? TEXT("4.0") : TEXT("4"));
			Cell.ExponentNeedle = FString::Printf(TEXT("%s(0.5)"), ExponentName(Exponent));
			if (Shape == 0)
			{
				Cell.ShapeNeedle = TEXT(" ** ");
			}
			else if (Shape == 1)
			{
				Cell.ShapeNeedle = FString::Printf(TEXT("%s Base = "), BaseName(Base));
			}
			else if (Shape == 2)
			{
				Cell.ShapeNeedle = FString::Printf(TEXT("const %s Base = "), BaseName(Base));
			}
			else
			{
				Cell.ShapeNeedle = FString::Printf(TEXT("PowerBaseValue%s%s()"), BaseToken(Base), ExponentToken(Exponent));
			}
			Cell.Expected = (Base == 9 || Exponent == 1) ? 106 : 105;
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpPowerFractionalExponentGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpPowerFractionalExponentGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpPowerFractionalExponentBase;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpPowerFractionalExponentGenerator;
	using AngelscriptTest::Generate::FOpPowerFractionalExponentParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpPowerFractionalExponentGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-POWER-FRACTIONAL-EXPONENT"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpPowerFractionalExponentIntFloat32ConstantFractionalExponent"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpPowerFractionalExponentGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpPowerFractionalExponentGenerator dump path=%s cases=80 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (80));
	REQUIRE((Cases.Num()) == (80));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpPowerFractionalExponentGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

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
		CHECK(Cases[Index].bLimitedObservation);
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.ShapeNeedle));
		CHECK(GeneratedBody.Contains(TEXT("**")));
		if (Index % 4 != 3)
		{
			CHECK(GeneratedBody.Contains(Expected.BaseNeedle));
			CHECK(GeneratedBody.Contains(Expected.ExponentNeedle));
		}
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}
	CHECK((CountOccurrences(Aggregate, TEXT("int ObserveNumericType(float32 Value)"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("int ObserveNumericType(float64 Value)"))) == (1));

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (OwnedCase));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangOpPowerFractionalExponentIntFloat32ConstantFractionalExponent()")));

	FOpPowerFractionalExponentParams DefaultParams;
	CHECK(Generator.BuildPowerSource(DefaultParams).Contains(TEXT("int Entry()")));
	FOpPowerFractionalExponentParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildPowerSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildPowerSource(ProbeParams).IsEmpty());
	FOpPowerFractionalExponentParams InvalidEnum = DefaultParams;
	InvalidEnum.Base = static_cast<EOpPowerFractionalExponentBase>(10);
	CHECK(Generator.BuildPowerSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-POWER-FRACTIONAL-EXPONENT-"))) == (80));
	for (const FExpectedCell& Expected : ExpectedCells)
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

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpPowerFractionalExponentGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpPowerFractionalExponentGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

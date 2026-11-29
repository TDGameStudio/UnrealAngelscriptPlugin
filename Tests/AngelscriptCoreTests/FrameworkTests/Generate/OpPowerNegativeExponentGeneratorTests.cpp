#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpPowerNegativeExponentGenerator.h"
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
		FString BaseType;
		FString ExpType;
		FString ShapeNeedle;
		int32 Expected = 0;
		bool bReject = false;
		bool bLimited = false;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-POWER-NEGATIVE-EXPONENT-INT-INT-CONSTANT-NEGATIVE_EXPONENT");
	static constexpr const TCHAR* ZeroCaseId =
		TEXT("LANG-OP-POWER-NEGATIVE-EXPONENT-INT-INT-CONSTANT-NEGATIVE_EXPONENT");

	static const TCHAR* TypeName(const int32 TypeIndex, const bool bExponent)
	{
		switch (TypeIndex)
		{
		case 0:
			return TEXT("int8");
		case 1:
			return TEXT("int16");
		case 2:
			return TEXT("int");
		case 3:
			return TEXT("int64");
		case 4:
			return bExponent ? TEXT("float32") : TEXT("uint8");
		case 5:
			return bExponent ? TEXT("float64") : TEXT("uint16");
		case 6:
			return TEXT("uint");
		case 7:
			return TEXT("uint64");
		case 8:
			return TEXT("float32");
		default:
			return TEXT("float64");
		}
	}

	static const TCHAR* TypeToken(const int32 TypeIndex, const bool bExponent)
	{
		switch (TypeIndex)
		{
		case 0:
			return TEXT("INT8");
		case 1:
			return TEXT("INT16");
		case 2:
			return TEXT("INT");
		case 3:
			return TEXT("INT64");
		case 4:
			return bExponent ? TEXT("FLOAT32") : TEXT("UINT8");
		case 5:
			return bExponent ? TEXT("FLOAT64") : TEXT("UINT16");
		case 6:
			return TEXT("UINT");
		case 7:
			return TEXT("UINT64");
		case 8:
			return TEXT("FLOAT32");
		default:
			return TEXT("FLOAT64");
		}
	}

	static bool IsFloat(const int32 TypeIndex, const bool bExponent)
	{
		return bExponent ? TypeIndex >= 4 : TypeIndex >= 8;
	}

	static bool IsUnsignedBase(const int32 Base)
	{
		return Base >= 4 && Base <= 7;
	}

	static bool IndependentIntegerResult(const int32 Base, const int32 Exp)
	{
		return !IsFloat(Base, false) && !IsFloat(Exp, true);
	}

	static bool IndependentReject(const int32 Base, const int32 Exp, const int32 Shape)
	{
		const bool bCompileTime = Shape == 0 || Shape == 2;
		if (bCompileTime && IsUnsignedBase(Base) && !IsFloat(Exp, true))
		{
			return true;
		}
		return !bCompileTime && IndependentIntegerResult(Base, Exp);
	}

	static bool IndependentLimited(const int32 Base, const int32 Exp)
	{
		return Base == 3 || Base == 7 || Base >= 8 || Exp == 3 || Exp >= 4;
	}

	static FString IndependentShapeNeedle(const int32 Shape, const TCHAR* BaseType, const TCHAR* ExpType)
	{
		if (Shape == 0)
		{
			return FString::Printf(TEXT("%s(2) ** %s(-2); // POWER_CAUSE"), BaseType, ExpType);
		}
		if (Shape == 3)
		{
			return TEXT("PowerBase_");
		}
		return TEXT("Base ** Exponent; // POWER_CAUSE");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kShapes[] = {
			TEXT("CONSTANT"), TEXT("MUTABLE_LVALUE"), TEXT("CONST_LVALUE"), TEXT("FUNCTION_RETURN")};
		TArray<FExpectedCell> Cells;
		Cells.SetNum(240);
		for (int32 Index = 0; Index < 240; ++Index)
		{
			const int32 Base = Index / 24;
			const int32 Exp = (Index / 4) % 6;
			const int32 Shape = Index % 4;
			FExpectedCell& Cell = Cells[Index];
			Cell.BaseType = TypeName(Base, false);
			Cell.ExpType = TypeName(Exp, true);
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-POWER-NEGATIVE-EXPONENT-%s-%s-%s-NEGATIVE_EXPONENT"),
				TypeToken(Base, false),
				TypeToken(Exp, true),
				kShapes[Shape]);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Base, Exp, Shape);
			Cell.Expected = 0;
			Cell.bLimited = !Cell.bReject && IndependentLimited(Base, Exp);
			Cell.ShapeNeedle = IndependentShapeNeedle(Shape, TypeName(Base, false), TypeName(Exp, true));
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpPowerNegativeExponentGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpPowerNegativeExponentGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpPowerNegativeExponentBase;
	using AngelscriptTest::Generate::EOpPowerNegativeExponentExponent;
	using AngelscriptTest::Generate::EOpPowerNegativeExponentShape;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpPowerNegativeExponentGenerator;
	using AngelscriptTest::Generate::FOpPowerNegativeExponentParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpPowerNegativeExponentGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-POWER-NEGATIVE-EXPONENT"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpPowerNegativeExponentIntIntConstantNegativeExponent"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpPowerNegativeExponentGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpPowerNegativeExponentGenerator dump path=%s cases=240 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (144));
	REQUIRE((Cases.Num()) == (240));
	REQUIRE((ExpectedCells.Num()) == (240));
	REQUIRE((RejectIds.Num()) == (96));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpPowerNegativeExponentGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 ZeroCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString()));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(TEXT("**")));
			CHECK(RejectSource.Contains(Expected.ShapeNeedle));
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			CHECK((Cases[Index].bLimitedObservation) == (Expected.bLimited));
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(TEXT("**")));
			CHECK(GeneratedBody.Contains(Expected.ShapeNeedle));
			CHECK(GeneratedBody.Contains(Expected.BaseType));
			CHECK(GeneratedBody.Contains(Expected.ExpType));
			if (Expected.Expected == 0)
			{
				++ZeroCount;
			}
		}
		if (Representative.Contains(Expected.EntryName))
		{
			const FString CaseSource = Expected.bReject
				? Generator.BuildRejectSource(Expected.CaseId)
				: Generator.BuildCaseSource(Expected.CaseId);
			FString GeneratedBody;
			CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}
	CHECK((RejectCount) == (96));
	CHECK(ZeroCount > 0);

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangOpPowerNegativeExponentIntIntConstantNegativeExponent()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangOpPowerNegativeExponentUintIntConstant")));

	FOpPowerNegativeExponentParams DefaultParams;
	DefaultParams.Base = EOpPowerNegativeExponentBase::Int;
	DefaultParams.Exponent = EOpPowerNegativeExponentExponent::Int;
	CHECK(Generator.BuildPowerSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildPowerSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildPowerSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildPowerSource(DefaultParams).IsEmpty());
	FOpPowerNegativeExponentParams InvalidEnum;
	InvalidEnum.Base = static_cast<EOpPowerNegativeExponentBase>(10);
	CHECK(Generator.BuildPowerSource(InvalidEnum).IsEmpty());
	FOpPowerNegativeExponentParams RejectParams;
	RejectParams.Base = EOpPowerNegativeExponentBase::Uint;
	RejectParams.Exponent = EOpPowerNegativeExponentExponent::Int;
	CHECK(Generator.BuildPowerSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK((Generator.GetExpected(ZeroCaseId)) == (0));
	bool bFoundZeroCase = false;
	for (int32 Index = 0; Index < Cases.Num(); ++Index)
	{
		if (Cases[Index].CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (0));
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-POWER-NEGATIVE-EXPONENT-"))) == (240));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (96));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpPowerNegativeExponentGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpPowerNegativeExponentGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

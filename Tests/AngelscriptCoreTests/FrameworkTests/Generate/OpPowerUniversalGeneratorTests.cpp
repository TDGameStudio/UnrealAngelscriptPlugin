#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpPowerUniversalGenerator.h"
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
		FString OperandNeedle;
		int32 Expected = 0;
		bool bReject = false;
		bool bFault = false;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-POWER-UNIVERSAL-INT-INT-CONSTANT-ZERO_EXPONENT");
	static constexpr const TCHAR* ZeroCaseId =
		TEXT("LANG-OP-POWER-UNIVERSAL-INT8-UINT8-CONST_LVALUE-OVERFLOW");

	static const TCHAR* TypeToken(const int32 TypeIndex)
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
			return TEXT("UINT8");
		case 5:
			return TEXT("UINT16");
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

	static bool IsFloat(const int32 TypeIndex)
	{
		return TypeIndex >= 8;
	}

	static bool IsUnsigned(const int32 TypeIndex)
	{
		return TypeIndex >= 4 && TypeIndex <= 7;
	}

	static bool IsInteger(const int32 TypeIndex)
	{
		return TypeIndex <= 7;
	}

	static bool IndependentIntegerResult(const int32 Base, const int32 Exp)
	{
		return !IsFloat(Base) && !IsFloat(Exp);
	}

	static bool IndependentMixedSigns(const int32 Base, const int32 Exp)
	{
		return IsInteger(Base) && IsInteger(Exp) && (IsUnsigned(Base) != IsUnsigned(Exp));
	}

	static bool IndependentReject(const int32 Base, const int32 Exp, const int32 Shape, const int32 Scenario)
	{
		const bool bCompileTime = Shape == 0 || Shape == 2;
		if (Scenario == 3 && bCompileTime)
		{
			return Shape == 0 || !IndependentMixedSigns(Base, Exp);
		}
		return !bCompileTime && IndependentIntegerResult(Base, Exp);
	}

	static bool IndependentFault(const int32 Base, const int32 Exp, const int32 Shape, const int32 Scenario)
	{
		const bool bCompileTime = Shape == 0 || Shape == 2;
		return Scenario == 3 && !bCompileTime && !IndependentIntegerResult(Base, Exp);
	}

	static int32 IndependentExpected(const int32 Base, const int32 Exp, const int32 Shape, const int32 Scenario)
	{
		if (IndependentReject(Base, Exp, Shape, Scenario) || IndependentFault(Base, Exp, Shape, Scenario))
		{
			return 0;
		}
		if (Scenario == 3 && Shape == 2 && IndependentMixedSigns(Base, Exp))
		{
			return 0;
		}
		return Scenario == 1 ? 2 : 1;
	}

	static FString IndependentNeedle(const int32 Shape, const int32 Scenario)
	{
		if (Shape == 3)
		{
			return TEXT("PowerBase_");
		}
		if (Shape == 0)
		{
			return Scenario == 1 ? TEXT(" ** ") : TEXT(" ** ");
		}
		return TEXT("Base ** Exponent; // POWER_CAUSE");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kShapes[] = {
			TEXT("CONSTANT"), TEXT("MUTABLE_LVALUE"), TEXT("CONST_LVALUE"), TEXT("FUNCTION_RETURN")};
		static const TCHAR* const kScenarios[] = {
			TEXT("ZERO_EXPONENT"), TEXT("ONE_EXPONENT"), TEXT("NEAR_LIMIT"), TEXT("OVERFLOW")};
		TArray<FExpectedCell> Cells;
		Cells.SetNum(1600);
		for (int32 Index = 0; Index < 1600; ++Index)
		{
			const int32 Base = Index / 160;
			const int32 Exp = (Index / 16) % 10;
			const int32 Shape = (Index / 4) % 4;
			const int32 Scenario = Index % 4;
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-POWER-UNIVERSAL-%s-%s-%s-%s"),
				TypeToken(Base),
				TypeToken(Exp),
				kShapes[Shape],
				kScenarios[Scenario]);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Base, Exp, Shape, Scenario);
			Cell.bFault = IndependentFault(Base, Exp, Shape, Scenario);
			Cell.Expected = IndependentExpected(Base, Exp, Shape, Scenario);
			Cell.OperandNeedle = IndependentNeedle(Shape, Scenario);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpPowerUniversalGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpPowerUniversalGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpPowerUniversalBase;
	using AngelscriptTest::Generate::EOpPowerUniversalExponent;
	using AngelscriptTest::Generate::EOpPowerUniversalScenario;
	using AngelscriptTest::Generate::EOpPowerUniversalShape;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpPowerUniversalGenerator;
	using AngelscriptTest::Generate::FOpPowerUniversalParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpPowerUniversalGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-POWER-UNIVERSAL"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpPowerUniversalIntIntConstantZeroExponent"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpPowerUniversalGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpPowerUniversalGenerator dump path=%s cases=1600 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (920));
	REQUIRE((Cases.Num()) == (1600));
	REQUIRE((RejectIds.Num()) == (680));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpPowerUniversalGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 FaultCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString()));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(TEXT("**")));
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
		}
		else if (Expected.bFault)
		{
			++FaultCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK((Cases[Index].ExpectedException) == (FString(TEXT("Overflow in exponent operation"))));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(TEXT("**")));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(TEXT("**")));
			CHECK(GeneratedBody.Contains(Expected.OperandNeedle));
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
	CHECK((RejectCount) == (680));
	CHECK((FaultCount) == (72));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangOpPowerUniversalIntIntConstantZeroExponent()")));

	FOpPowerUniversalParams DefaultParams;
	DefaultParams.Base = EOpPowerUniversalBase::Int;
	DefaultParams.Exponent = EOpPowerUniversalExponent::Int;
	CHECK(Generator.BuildPowerSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildPowerSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildPowerSource(DefaultParams).IsEmpty());
	FOpPowerUniversalParams InvalidEnum;
	InvalidEnum.Base = static_cast<EOpPowerUniversalBase>(10);
	CHECK(Generator.BuildPowerSource(InvalidEnum).IsEmpty());
	FOpPowerUniversalParams RejectParams;
	RejectParams.Scenario = EOpPowerUniversalScenario::Overflow;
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
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-POWER-UNIVERSAL-"))) == (1600));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (680));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpPowerUniversalGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpPowerUniversalGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

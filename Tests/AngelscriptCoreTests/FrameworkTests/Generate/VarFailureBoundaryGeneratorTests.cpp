#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestVarFailureBoundaryGenerator.h"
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
		FString Needle;
		int32 Expected = 0;
		bool bReject = false;
		bool bFault = false;
		bool bUninit = false;
		bool bDiscard = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-VAR-FAILURE-BOUNDARY-FRESH_MODULE-LONG_IDENTIFIER");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentReject(const TCHAR* Scenario)
	{
		return FCString::Strcmp(Scenario, TEXT("USE_BEFORE_DECLARATION")) == 0
			|| FCString::Strcmp(Scenario, TEXT("USE_AFTER_SCOPE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("DUPLICATE_SAME_SCOPE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("INCOMPATIBLE_INITIALIZER")) == 0
			|| FCString::Strcmp(Scenario, TEXT("MUTABLE_GLOBAL")) == 0
			|| FCString::Strcmp(Scenario, TEXT("REFERENCE_GLOBAL")) == 0;
	}

	static bool IndependentFault(const TCHAR* Scenario)
	{
		return FCString::Strcmp(Scenario, TEXT("INITIALIZER_EXCEPTION")) == 0
			|| FCString::Strcmp(Scenario, TEXT("FAILED_INITIALIZER_ATOMICITY")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Scenario)
	{
		if (FCString::Strcmp(Scenario, TEXT("LONG_IDENTIFIER")) == 0
			|| FCString::Strcmp(Scenario, TEXT("MODULE_DISCARD")) == 0)
		{
			return 61;
		}
		if (FCString::Strcmp(Scenario, TEXT("MANY_LOCALS_SUPPORTED")) == 0
			|| FCString::Strcmp(Scenario, TEXT("STACK_FRAME_PRESSURE")) == 0)
		{
			return 128;
		}
		if (FCString::Strcmp(Scenario, TEXT("MANY_LOCALS_BOUNDARY")) == 0)
		{
			return 2048;
		}
		return 0;
	}

	static FString IndependentNeedle(const TCHAR* Scenario)
	{
		if (FCString::Strcmp(Scenario, TEXT("USE_BEFORE_DECLARATION")) == 0)
		{
			return TEXT("int Captured = Value;");
		}
		if (FCString::Strcmp(Scenario, TEXT("USE_AFTER_SCOPE")) == 0)
		{
			return TEXT("return ScopedValue;");
		}
		if (FCString::Strcmp(Scenario, TEXT("DUPLICATE_SAME_SCOPE")) == 0)
		{
			return TEXT("int DuplicateValue = 31;");
		}
		if (FCString::Strcmp(Scenario, TEXT("INCOMPATIBLE_INITIALIZER")) == 0)
		{
			return TEXT("FNativeCaseValue(37)");
		}
		if (FCString::Strcmp(Scenario, TEXT("MUTABLE_GLOBAL")) == 0)
		{
			return TEXT("MutableBoundaryGlobal");
		}
		if (FCString::Strcmp(Scenario, TEXT("REFERENCE_GLOBAL")) == 0)
		{
			return TEXT("ReferenceBoundaryGlobal");
		}
		if (FCString::Strcmp(Scenario, TEXT("UNINITIALIZED_READ")) == 0)
		{
			return TEXT("int Value;");
		}
		if (FCString::Strcmp(Scenario, TEXT("INITIALIZER_EXCEPTION")) == 0)
		{
			return TEXT("41 / Zero");
		}
		if (FCString::Strcmp(Scenario, TEXT("FAILED_INITIALIZER_ATOMICITY")) == 0)
		{
			return TEXT("1 / Zero");
		}
		if (FCString::Strcmp(Scenario, TEXT("LONG_IDENTIFIER")) == 0)
		{
			return TEXT("LongVariable_");
		}
		if (FCString::Strcmp(Scenario, TEXT("MANY_LOCALS_SUPPORTED")) == 0)
		{
			return TEXT("Local0127");
		}
		if (FCString::Strcmp(Scenario, TEXT("MANY_LOCALS_BOUNDARY")) == 0)
		{
			return TEXT("Local2047");
		}
		if (FCString::Strcmp(Scenario, TEXT("STACK_FRAME_PRESSURE")) == 0)
		{
			return TEXT("PressureValue127");
		}
		return TEXT("FDiscardVariableOwner");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kRecoveries[] = {TEXT("FRESH_MODULE"), TEXT("SAME_MODULE_OR_CONTEXT")};
		static const TCHAR* const kScenarios[] = {
			TEXT("USE_BEFORE_DECLARATION"), TEXT("USE_AFTER_SCOPE"), TEXT("DUPLICATE_SAME_SCOPE"),
			TEXT("INCOMPATIBLE_INITIALIZER"), TEXT("MUTABLE_GLOBAL"), TEXT("REFERENCE_GLOBAL"),
			TEXT("UNINITIALIZED_READ"), TEXT("INITIALIZER_EXCEPTION"), TEXT("FAILED_INITIALIZER_ATOMICITY"),
			TEXT("LONG_IDENTIFIER"), TEXT("MANY_LOCALS_SUPPORTED"), TEXT("MANY_LOCALS_BOUNDARY"),
			TEXT("STACK_FRAME_PRESSURE"), TEXT("MODULE_DISCARD")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(28);
		for (int32 Index = 0; Index < 28; ++Index)
		{
			const TCHAR* const Recovery = kRecoveries[Index / 14];
			const TCHAR* const Scenario = kScenarios[Index % 14];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-VAR-FAILURE-BOUNDARY-%s-%s"), Recovery, Scenario);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Scenario);
			Cell.bFault = IndependentFault(Scenario);
			Cell.bUninit = FCString::Strcmp(Scenario, TEXT("UNINITIALIZED_READ")) == 0;
			Cell.bDiscard = FCString::Strcmp(Scenario, TEXT("MODULE_DISCARD")) == 0;
			Cell.Expected = Cell.bReject || Cell.bFault || Cell.bUninit ? 0 : IndependentExpected(Scenario);
			Cell.Needle = IndependentNeedle(Scenario);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.VarFailureBoundaryGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][VarFailureBoundaryGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EVarFailureRecovery;
	using AngelscriptTest::Generate::EVarFailureScenario;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FVarFailureBoundaryGenerator;
	using AngelscriptTest::Generate::FVarFailureBoundaryParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FVarFailureBoundaryGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-VAR-FAILURE-BOUNDARY"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangVarFailureBoundaryFreshModuleLongIdentifier"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("VarFailureBoundaryGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(
		LogTemp,
		Display,
		TEXT("VarFailureBoundaryGenerator dump path=%s cases=28 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (16));
	REQUIRE((Cases.Num()) == (28));
	REQUIRE((RejectIds.Num()) == (12));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/VarFailureBoundaryGenerator/RepresentativeSources.as"));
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
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK((GeneratedBody) == (GoldBody));
			}
		}
		else if (Expected.bFault)
		{
			++FaultCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			CHECK((Cases[Index].ExpectedException) == (FString(TEXT("Divide by zero"))));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK((GeneratedBody) == (GoldBody));
			}
		}
		else if (Expected.bUninit)
		{
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK(Cases[Index].bLimitedObservation);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			if (Expected.bDiscard)
			{
				CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
				CHECK(Cases[Index].bLimitedObservation);
			}
			else
			{
				CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			}
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK((GeneratedBody) == (GoldBody));
			}
		}
	}
	CHECK((RejectCount) == (12));
	CHECK((FaultCount) == (4));
	CHECK((CountOccurrences(Aggregate, TEXT("class FDiscardVariableOwner\n"))) == (1));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FVarFailureBoundaryParams DefaultParams;
	CHECK(Generator.BuildBoundarySource(DefaultParams).IsEmpty());
	FVarFailureBoundaryParams ProbeParams;
	ProbeParams.Scenario = EVarFailureScenario::LongIdentifier;
	CHECK(Generator.BuildBoundarySource(ProbeParams).Contains(TEXT("int Entry()")));
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildBoundarySource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildBoundarySource(ProbeParams).IsEmpty());
	FVarFailureBoundaryParams InvalidEnum;
	InvalidEnum.Scenario = static_cast<EVarFailureScenario>(14);
	CHECK(Generator.BuildBoundarySource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[9].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[9].CaseId) == (ExpectedCells[9].CaseId));
	CHECK(Relisted[9].ExpectedReturn.IsSet());
	CHECK((Relisted[9].ExpectedReturn.Get(MIN_int32)) == (61));

	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-VAR-FAILURE-BOUNDARY-"))) == (28));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (12));
	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/VarFailureBoundaryGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\VarFailureBoundaryGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/VarFailureBoundaryGenerator.as"),
		Dump,
		ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("VarFailureBoundaryGenerator.as")),
		Dump,
		FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

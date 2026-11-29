#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestCtorBoundaryGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace CtorBoundaryGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
	bool bFault = false;
	bool bLimited = false;
};

static constexpr const TCHAR* ProbeCaseId =
	TEXT("LANG-CTOR-BOUNDARY-DUPLICATE_DEFAULT_SIGNATURE-COMPILE_OR_EXECUTION_STATE");
static constexpr const TCHAR* ZeroCaseId =
	TEXT("LANG-CTOR-BOUNDARY-DUPLICATE_PARAMETER_SIGNATURE-COMPILE_OR_EXECUTION_STATE");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static bool IndependentReject(const TCHAR* Scenario)
{
	return FCString::Strcmp(Scenario, TEXT("MISMATCHED_CONSTRUCTOR_NAME")) == 0
		|| FCString::Strcmp(Scenario, TEXT("CONSTRUCTOR_VALUE_RETURN")) == 0
		|| FCString::Strcmp(Scenario, TEXT("SUPER_OUTSIDE_CONSTRUCTOR")) == 0
		|| FCString::Strcmp(Scenario, TEXT("REPEATED_SUPER")) == 0
		|| FCString::Strcmp(Scenario, TEXT("MISSING_BASE_ARGUMENT")) == 0
		|| FCString::Strcmp(Scenario, TEXT("AMBIGUOUS_BASE_ARGUMENT")) == 0
		|| FCString::Strcmp(Scenario, TEXT("INACCESSIBLE_BASE")) == 0
		|| FCString::Strcmp(Scenario, TEXT("RECURSIVE_VALUE_FIELD_DIRECT")) == 0
		|| FCString::Strcmp(Scenario, TEXT("RECURSIVE_VALUE_FIELD_INDIRECT")) == 0
		|| FCString::Strcmp(Scenario, TEXT("MUTABLE_REFERENCE_GLOBAL")) == 0;
}

static bool IndependentFault(const TCHAR* Scenario)
{
	return FCString::Strcmp(Scenario, TEXT("RECURSIVE_CONSTRUCTOR_DIRECT")) == 0
		|| FCString::Strcmp(Scenario, TEXT("RECURSIVE_CONSTRUCTOR_INDIRECT")) == 0;
}

static bool IndependentLimited(const TCHAR* Scenario, const TCHAR* Observation)
{
	if (FCString::Strcmp(Scenario, TEXT("DUPLICATE_PARAMETER_SIGNATURE")) == 0)
	{
		return true;
	}
	if (FCString::Strcmp(Scenario, TEXT("MODULE_DISCARD_CONST_VALUE_GLOBAL")) == 0
		|| FCString::Strcmp(Scenario, TEXT("ENGINE_SHUTDOWN_CONST_VALUE_GLOBAL")) == 0)
	{
		return FCString::Strcmp(Observation, TEXT("COMPILE_OR_EXECUTION_STATE")) != 0;
	}
	return FCString::Strcmp(Observation, TEXT("COMPILE_OR_EXECUTION_STATE")) != 0;
}

static int32 IndependentExpected(const TCHAR* Scenario)
{
	if (FCString::Strcmp(Scenario, TEXT("DUPLICATE_DEFAULT_SIGNATURE")) == 0)
	{
		return 42;
	}
	if (FCString::Strcmp(Scenario, TEXT("SUPER_AFTER_STATEMENT")) == 0)
	{
		return 7;
	}
	if (FCString::Strcmp(Scenario, TEXT("MODULE_DISCARD_CONST_VALUE_GLOBAL")) == 0
		|| FCString::Strcmp(Scenario, TEXT("ENGINE_SHUTDOWN_CONST_VALUE_GLOBAL")) == 0)
	{
		return 71;
	}
	return 0;
}

static FString IndependentNeedle(const TCHAR* Scenario)
{
	if (FCString::Strcmp(Scenario, TEXT("DUPLICATE_DEFAULT_SIGNATURE")) == 0)
	{
		return TEXT("RecordConstructorBoundaryMarker(42)");
	}
	if (FCString::Strcmp(Scenario, TEXT("DUPLICATE_PARAMETER_SIGNATURE")) == 0)
	{
		return TEXT("FBoundaryValueDUPLICATEPARAMETERSIGNATURE(int OtherValue)");
	}
	if (FCString::Strcmp(Scenario, TEXT("MISMATCHED_CONSTRUCTOR_NAME")) == 0)
	{
		return TEXT("FBoundaryOther()");
	}
	if (FCString::Strcmp(Scenario, TEXT("CONSTRUCTOR_VALUE_RETURN")) == 0)
	{
		return TEXT("return 1;");
	}
	if (FCString::Strcmp(Scenario, TEXT("SUPER_OUTSIDE_CONSTRUCTOR")) == 0)
	{
		return TEXT("void InvokeSuperOutsideConstructor()");
	}
	if (FCString::Strcmp(Scenario, TEXT("SUPER_AFTER_STATEMENT")) == 0)
	{
		return TEXT("super(7);");
	}
	if (FCString::Strcmp(Scenario, TEXT("REPEATED_SUPER")) == 0)
	{
		return TEXT("\t\tsuper();\n\t\tsuper();");
	}
	if (FCString::Strcmp(Scenario, TEXT("MISSING_BASE_ARGUMENT")) == 0)
	{
		return TEXT("FBoundaryBaseMISSINGBASEARGUMENT(int Value)");
	}
	if (FCString::Strcmp(Scenario, TEXT("AMBIGUOUS_BASE_ARGUMENT")) == 0)
	{
		return TEXT("super(1);");
	}
	if (FCString::Strcmp(Scenario, TEXT("INACCESSIBLE_BASE")) == 0)
	{
		return TEXT("private FBoundaryBaseINACCESSIBLEBASE()");
	}
	if (FCString::Strcmp(Scenario, TEXT("RECURSIVE_VALUE_FIELD_DIRECT")) == 0)
	{
		return TEXT("FBoundaryRecursiveRECURSIVEVALUEFIELDDIRECT Nested;");
	}
	if (FCString::Strcmp(Scenario, TEXT("RECURSIVE_VALUE_FIELD_INDIRECT")) == 0)
	{
		return TEXT("FBoundaryRecursiveARECURSIVEVALUEFIELDINDIRECT");
	}
	if (FCString::Strcmp(Scenario, TEXT("RECURSIVE_CONSTRUCTOR_DIRECT")) == 0)
	{
		return TEXT("FBoundaryRecursiveRECURSIVECONSTRUCTORDIRECT Next = FBoundaryRecursiveRECURSIVECONSTRUCTORDIRECT()");
	}
	if (FCString::Strcmp(Scenario, TEXT("RECURSIVE_CONSTRUCTOR_INDIRECT")) == 0)
	{
		return TEXT("FBoundaryRecursiveBRECURSIVECONSTRUCTORINDIRECT Next");
	}
	if (FCString::Strcmp(Scenario, TEXT("MUTABLE_REFERENCE_GLOBAL")) == 0)
	{
		return TEXT("FBoundaryRetainedMUTABLEREFERENCEGLOBAL RetainedGlobal");
	}
	return TEXT("const FBoundaryRetained");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kScenarios[] = {
		TEXT("DUPLICATE_DEFAULT_SIGNATURE"),
		TEXT("DUPLICATE_PARAMETER_SIGNATURE"),
		TEXT("MISMATCHED_CONSTRUCTOR_NAME"),
		TEXT("CONSTRUCTOR_VALUE_RETURN"),
		TEXT("SUPER_OUTSIDE_CONSTRUCTOR"),
		TEXT("SUPER_AFTER_STATEMENT"),
		TEXT("REPEATED_SUPER"),
		TEXT("MISSING_BASE_ARGUMENT"),
		TEXT("AMBIGUOUS_BASE_ARGUMENT"),
		TEXT("INACCESSIBLE_BASE"),
		TEXT("RECURSIVE_VALUE_FIELD_DIRECT"),
		TEXT("RECURSIVE_VALUE_FIELD_INDIRECT"),
		TEXT("RECURSIVE_CONSTRUCTOR_DIRECT"),
		TEXT("RECURSIVE_CONSTRUCTOR_INDIRECT"),
		TEXT("MUTABLE_REFERENCE_GLOBAL"),
		TEXT("MODULE_DISCARD_CONST_VALUE_GLOBAL"),
		TEXT("ENGINE_SHUTDOWN_CONST_VALUE_GLOBAL"),
	};
	static const TCHAR* const kObservations[] = {
		TEXT("COMPILE_OR_EXECUTION_STATE"),
		TEXT("DIAGNOSTIC_OR_METADATA"),
		TEXT("LIFECYCLE_CLEANUP"),
		TEXT("RECOVERY_OR_TEARDOWN"),
	};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(68);
	for (int32 Index = 0; Index < 68; ++Index)
	{
		const TCHAR* const Scenario = kScenarios[Index / 4];
		const TCHAR* const Observation = kObservations[Index % 4];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CTOR-BOUNDARY-%s-%s"), Scenario, Observation);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Scenario);
		Cell.bFault = IndependentFault(Scenario);
		Cell.bLimited = IndependentLimited(Scenario, Observation);
		Cell.Expected = (Cell.bReject || Cell.bFault) ? 0 : IndependentExpected(Scenario);
		Cell.Needle = IndependentNeedle(Scenario);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.CtorBoundaryGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][CtorBoundaryGenerator]")
{
	using namespace CtorBoundaryGeneratorTestHelpers;

	using AngelscriptTest::Generate::ECtorBoundaryObservation;
	using AngelscriptTest::Generate::ECtorBoundaryScenario;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FCtorBoundaryGenerator;
	using AngelscriptTest::Generate::FCtorBoundaryParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FCtorBoundaryGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CTOR-BOUNDARY")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangCtorBoundaryDuplicateDefaultSignatureCompileOrExecutionState")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("CtorBoundaryGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("CtorBoundaryGenerator dump path=%s cases=68 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 28);
	REQUIRE(Cases.Num() == 68);
	CHECK(RejectIds.Num() == 40);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangCtorBoundaryDuplicateDefaultSignatureCompileOrExecutionState()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangCtorBoundaryMismatchedConstructorNameCompileOrExecutionState()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangCtorBoundaryRecursiveConstructorDirectCompileOrExecutionState()")));
	CHECK(CountOccurrences(Aggregate, TEXT("void RecordConstructorBoundaryMarker(int Marker)")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/CtorBoundaryGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 FaultCount = 0;
	int32 ZeroCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK(Cases[Index].EntryDeclaration == FString());
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedException.IsEmpty());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
		else if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedException == FString(TEXT("Stack overflow")));
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("constructor-boundary")));
			CHECK(Cases[Index].bLimitedObservation == Expected.bLimited);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(Aggregate.Contains(Expected.Needle));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Cases[Index].ExpectedException.IsEmpty());
			CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("constructor-boundary")));
			CHECK(Cases[Index].bLimitedObservation == Expected.bLimited);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(Aggregate.Contains(Expected.Needle));
			if (Expected.Expected == 0)
			{
				++ZeroCount;
			}
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 40);
	CHECK(FaultCount == 8);
	CHECK(ZeroCount == 4);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangCtorBoundaryDuplicateDefaultSignatureCompileOrExecutionState()")));

	FCtorBoundaryParams DefaultParams;
	CHECK(Generator.BuildConstructorBoundarySource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildConstructorBoundarySource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildConstructorBoundarySource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Scenario = ECtorBoundaryScenario::MismatchedConstructorName;
	CHECK(Generator.BuildConstructorBoundarySource(DefaultParams).IsEmpty());
	DefaultParams.Scenario = ECtorBoundaryScenario::DuplicateDefaultSignature;
	DefaultParams.Observation = static_cast<ECtorBoundaryObservation>(4);
	CHECK(Generator.BuildConstructorBoundarySource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);
	CHECK(Generator.GetExpected(ZeroCaseId) == 0);
	bool bFoundZeroCase = false;
	for (const FGeneratedCaseInfo& Info : Cases)
	{
		if (Info.CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Info.ExpectedReturn.IsSet());
			CHECK(Info.ExpectedReturn.Get(MIN_int32) == 0);
		}
	}
	CHECK(bFoundZeroCase);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == 42);

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/CtorBoundaryGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\CtorBoundaryGenerator.as"))));
	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CTOR-BOUNDARY-")) == 68);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 40);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/CtorBoundaryGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("CtorBoundaryGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

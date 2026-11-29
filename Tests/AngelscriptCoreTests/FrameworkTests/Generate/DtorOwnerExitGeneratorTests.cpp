#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestDtorOwnerExitGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace DtorOwnerExitGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bFault = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-DTOR-OWNER-EXIT-LOCAL_BLOCK_END-ONE-EVENT_ORDER");

static bool IndependentFault(const TCHAR* Scenario)
{
	return FCString::Strcmp(Scenario, TEXT("LOCAL_EXCEPTION")) == 0
		|| FCString::Strcmp(Scenario, TEXT("NESTED_LOCAL_EXCEPTION")) == 0
		|| FCString::Strcmp(Scenario, TEXT("FIELD_EXCEPTION")) == 0
		|| FCString::Strcmp(Scenario, TEXT("BASE_DERIVED_EXCEPTION")) == 0
		|| FCString::Strcmp(Scenario, TEXT("TEMPORARY_EXCEPTION")) == 0
		|| FCString::Strcmp(Scenario, TEXT("RETURNED_VALUE_EXCEPTION")) == 0
		|| FCString::Strcmp(Scenario, TEXT("ARGUMENT_COPY_EXCEPTION")) == 0
		|| FCString::Strcmp(Scenario, TEXT("REFERENCE_EXCEPTION")) == 0;
}

static FString IndependentNeedle(const TCHAR* Scenario, const TCHAR* Nesting, const int32 Route)
{
	if (FCString::Strcmp(Scenario, TEXT("MODULE_DISCARD_GLOBAL")) == 0
		|| FCString::Strcmp(Scenario, TEXT("ENGINE_SHUTDOWN_GLOBAL")) == 0)
	{
		return FString::Printf(TEXT("return %d;"), Route);
	}
	if (FCString::Strcmp(Nesting, TEXT("NESTED_CALLS")) == 0)
	{
		return TEXT("Call1()");
	}
	if (FCString::Strcmp(Nesting, TEXT("RECURSION")) == 0)
	{
		return TEXT("Recursive(");
	}
	if (FCString::Strcmp(Scenario, TEXT("ARGUMENT_COPY_RETURN")) == 0
		|| FCString::Strcmp(Scenario, TEXT("ARGUMENT_COPY_ABORT")) == 0)
	{
		return TEXT("ConsumeExitValueByValue(");
	}
	if (IndependentFault(Scenario))
	{
		return TEXT("1 / Zero");
	}
	return FString::Printf(TEXT("ReachDestructorExitTerminal(%d)"), Route);
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kScenarios[] = {
		TEXT("LOCAL_BLOCK_END"), TEXT("LOCAL_RETURN"), TEXT("LOCAL_EARLY_RETURN"), TEXT("LOCAL_BREAK"),
		TEXT("LOCAL_CONTINUE"), TEXT("LOCAL_SWITCH_EXIT"), TEXT("LOCAL_EXCEPTION"), TEXT("LOCAL_ABORT"),
		TEXT("LOCAL_UNPREPARE"), TEXT("NESTED_LOCAL_BLOCK_END"), TEXT("NESTED_LOCAL_RETURN"),
		TEXT("NESTED_LOCAL_EXCEPTION"), TEXT("FIELD_BLOCK_END"), TEXT("FIELD_RETURN"), TEXT("FIELD_EXCEPTION"),
		TEXT("FIELD_ABORT"), TEXT("BASE_DERIVED_BLOCK_END"), TEXT("BASE_DERIVED_RETURN"),
		TEXT("BASE_DERIVED_EXCEPTION"), TEXT("BASE_DERIVED_ABORT"), TEXT("TEMPORARY_STATEMENT_END"),
		TEXT("TEMPORARY_EARLY_RETURN"), TEXT("TEMPORARY_EXCEPTION"), TEXT("RETURNED_VALUE_CONSUME"),
		TEXT("RETURNED_VALUE_DISCARD"), TEXT("RETURNED_VALUE_EXCEPTION"), TEXT("ARGUMENT_COPY_RETURN"),
		TEXT("ARGUMENT_COPY_EXCEPTION"), TEXT("ARGUMENT_COPY_ABORT"), TEXT("REFERENCE_SCOPE_END"),
		TEXT("REFERENCE_ALIAS_SCOPE_END"), TEXT("REFERENCE_RETURN"), TEXT("REFERENCE_EXCEPTION"),
		TEXT("REFERENCE_ABORT"), TEXT("REFERENCE_UNPREPARE"), TEXT("MODULE_DISCARD_GLOBAL"),
		TEXT("ENGINE_SHUTDOWN_GLOBAL")};
	static const TCHAR* const kNestings[] = {
		TEXT("ONE"), TEXT("SEQUENTIAL"), TEXT("NESTED_SCOPES"), TEXT("NESTED_CALLS"), TEXT("LOOP"),
		TEXT("RECURSION")};
	static const TCHAR* const kObservations[] = {
		TEXT("EVENT_ORDER"), TEXT("OWNERSHIP_ONCE"), TEXT("TERMINAL_STATE_RECOVERY")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(666);
	for (int32 Index = 0; Index < 666; ++Index)
	{
		const TCHAR* const Scenario = kScenarios[Index / 18];
		const TCHAR* const Nesting = kNestings[(Index / 3) % 6];
		const TCHAR* const Observation = kObservations[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-DTOR-OWNER-EXIT-%s-%s-%s"), Scenario, Nesting, Observation);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bFault = IndependentFault(Scenario);
		const int32 Route = (Index / 18) + 1;
		Cell.Expected = Cell.bFault ? 0 : Route;
		Cell.Needle = IndependentNeedle(Scenario, Nesting, Route);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.DtorOwnerExitGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][DtorOwnerExitGenerator]")
{
	using namespace DtorOwnerExitGeneratorTestHelpers;

	using AngelscriptTest::Generate::EDtorOwnerExitScenario;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FDtorOwnerExitGenerator;
	using AngelscriptTest::Generate::FDtorOwnerExitParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FDtorOwnerExitGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-DTOR-OWNER-EXIT")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangDtorOwnerExitLocalBlockEndOneEventOrder")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("DtorOwnerExitGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("DtorOwnerExitGenerator dump path=%s cases=666 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 666);
	REQUIRE(Cases.Num() == 666);

	int32 FaultCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK(Cases[Index].ExpectedException == FString(TEXT("Divide by zero")));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		}
		else
		{
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
		}
	}
	CHECK(FaultCount == 144);

	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangDtorOwnerExitLocalBlockEndOneEventOrder()")));
	CHECK(CountOccurrences(Aggregate, TEXT("struct FExitValue\n{")) == 1);
	CHECK(CountOccurrences(Aggregate, TEXT("int ObserveExitValue(const FExitValue& Value)")) == 1);

	FDtorOwnerExitParams DefaultParams;
	CHECK(Generator.BuildDestructorExitSource(DefaultParams).Contains(TEXT("int Entry()")));
	FDtorOwnerExitParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildDestructorExitSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildDestructorExitSource(ProbeParams).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/DtorOwnerExitGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		{ INFO(TCHAR_TO_UTF8(*Expected.CaseId)); CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody)); }
		{ INFO(TCHAR_TO_UTF8(*Expected.Needle)); CHECK(GeneratedBody.Contains(Expected.Needle)); }
		if (Expected.bFault)
		{
			CHECK((GeneratedBody.Contains(TEXT("1 / Zero"))
				|| Generator.BuildCaseSource(Expected.CaseId).Contains(TEXT("1 / Zero"))));
		}
		CHECK(CountOccurrences(Dump, FString::Printf(TEXT("// Case: %s\n"), *Expected.CaseId)) == 1);
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FDtorOwnerExitParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildDestructorExitSource(InvalidName).IsEmpty());
	FDtorOwnerExitParams InvalidEnum = DefaultParams;
	InvalidEnum.Scenario = static_cast<EDtorOwnerExitScenario>(37);
	CHECK(Generator.BuildDestructorExitSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-DTOR-DECLARATION-IMPLICIT_SCRIPT_VALUE-COMPILE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == 1);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: ")) == 666);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/DtorOwnerExitGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("DtorOwnerExitGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

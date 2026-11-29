#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestDtorDeclarationGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace DtorDeclarationGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
	bool bFault = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-DTOR-DECLARATION-IMPLICIT_SCRIPT_VALUE-COMPILE");

static int32 IndependentExpected(const TCHAR* Scenario)
{
	if (FCString::Strcmp(Scenario, TEXT("IMPLICIT_SCRIPT_VALUE")) == 0)
	{
		return 41;
	}
	if (FCString::Strcmp(Scenario, TEXT("DECLARED_SCRIPT_VALUE")) == 0)
	{
		return 42;
	}
	if (FCString::Strcmp(Scenario, TEXT("IMPLICIT_SCRIPT_REFERENCE")) == 0)
	{
		return 43;
	}
	if (FCString::Strcmp(Scenario, TEXT("DECLARED_SCRIPT_REFERENCE")) == 0)
	{
		return 44;
	}
	if (FCString::Strcmp(Scenario, TEXT("NATIVE_VALUE")) == 0)
	{
		return 45;
	}
	if (FCString::Strcmp(Scenario, TEXT("NATIVE_REFERENCE")) == 0)
	{
		return 46;
	}
	if (FCString::Strcmp(Scenario, TEXT("EMPTY_DESTRUCTOR")) == 0)
	{
		return 47;
	}
	if (FCString::Strcmp(Scenario, TEXT("FIELD_DESTRUCTOR")) == 0)
	{
		return 48;
	}
	if (FCString::Strcmp(Scenario, TEXT("BASE_DERIVED_DESTRUCTOR")) == 0)
	{
		return 49;
	}
	if (FCString::Strcmp(Scenario, TEXT("PRIVATE_DESTRUCTOR")) == 0)
	{
		return 50;
	}
	return 0;
}

static FString IndependentNeedle(const TCHAR* Scenario)
{
	if (FCString::Strcmp(Scenario, TEXT("IMPLICIT_SCRIPT_VALUE")) == 0)
	{
		return TEXT("FImplicitValue Object;");
	}
	if (FCString::Strcmp(Scenario, TEXT("DECLARED_SCRIPT_VALUE")) == 0)
	{
		return TEXT("FDeclaredValue Object;");
	}
	if (FCString::Strcmp(Scenario, TEXT("IMPLICIT_SCRIPT_REFERENCE")) == 0)
	{
		return TEXT("FImplicitReference Object = FImplicitReference();");
	}
	if (FCString::Strcmp(Scenario, TEXT("DECLARED_SCRIPT_REFERENCE")) == 0)
	{
		return TEXT("FDeclaredReference Object = FDeclaredReference();");
	}
	if (FCString::Strcmp(Scenario, TEXT("NATIVE_VALUE")) == 0)
	{
		return TEXT("FNativeCaseValue Object(45);");
	}
	if (FCString::Strcmp(Scenario, TEXT("NATIVE_REFERENCE")) == 0)
	{
		return TEXT("CreateNativeCaseReference(46)");
	}
	if (FCString::Strcmp(Scenario, TEXT("EMPTY_DESTRUCTOR")) == 0)
	{
		return TEXT("FEmptyDestructor Object;");
	}
	if (FCString::Strcmp(Scenario, TEXT("FIELD_DESTRUCTOR")) == 0)
	{
		return TEXT("FFieldOwner Object;");
	}
	if (FCString::Strcmp(Scenario, TEXT("BASE_DERIVED_DESTRUCTOR")) == 0)
	{
		return TEXT("FDestructorDerived Object = FDestructorDerived();");
	}
	if (FCString::Strcmp(Scenario, TEXT("PRIVATE_DESTRUCTOR")) == 0)
	{
		return TEXT("FPrivateDestructor Object = FPrivateDestructor();");
	}
	if (FCString::Strcmp(Scenario, TEXT("THROWING_DESTRUCTOR")) == 0)
	{
		return TEXT("FThrowingDestructor Object = FThrowingDestructor();");
	}
	if (FCString::Strcmp(Scenario, TEXT("THROWING_DERIVED_MEMBERS_BASE")) == 0)
	{
		return TEXT("FThrowingDerived Object = FThrowingDerived();");
	}
	return TEXT("FMalformedDestructor");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kScenarios[] = {
		TEXT("IMPLICIT_SCRIPT_VALUE"), TEXT("DECLARED_SCRIPT_VALUE"), TEXT("IMPLICIT_SCRIPT_REFERENCE"),
		TEXT("DECLARED_SCRIPT_REFERENCE"), TEXT("NATIVE_VALUE"), TEXT("NATIVE_REFERENCE"),
		TEXT("EMPTY_DESTRUCTOR"), TEXT("FIELD_DESTRUCTOR"), TEXT("BASE_DERIVED_DESTRUCTOR"),
		TEXT("PRIVATE_DESTRUCTOR"), TEXT("THROWING_DESTRUCTOR"), TEXT("THROWING_DERIVED_MEMBERS_BASE"),
		TEXT("MALFORMED_DESTRUCTOR")};
	static const TCHAR* const kObservations[] = {
		TEXT("COMPILE"), TEXT("METADATA"), TEXT("RUNTIME"), TEXT("CLEANUP")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(52);
	for (int32 Index = 0; Index < 52; ++Index)
	{
		const TCHAR* const Scenario = kScenarios[Index / 4];
		const TCHAR* const Observation = kObservations[Index % 4];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-DTOR-DECLARATION-%s-%s"), Scenario, Observation);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = IndependentNeedle(Scenario);
		Cell.bReject = FCString::Strcmp(Scenario, TEXT("MALFORMED_DESTRUCTOR")) == 0;
		Cell.bFault = !Cell.bReject
			&& (FCString::Strcmp(Scenario, TEXT("THROWING_DESTRUCTOR")) == 0
				|| FCString::Strcmp(Scenario, TEXT("THROWING_DERIVED_MEMBERS_BASE")) == 0);
		Cell.Expected = (Cell.bReject || Cell.bFault) ? 0 : IndependentExpected(Scenario);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.DtorDeclarationGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][DtorDeclarationGenerator]")
{
	using namespace DtorDeclarationGeneratorTestHelpers;

	using AngelscriptTest::Generate::EDtorDeclarationScenario;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FDtorDeclarationGenerator;
	using AngelscriptTest::Generate::FDtorDeclarationParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FDtorDeclarationGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-DTOR-DECLARATION")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangDtorDeclarationImplicitScriptValueCompile")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("DtorDeclarationGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("DtorDeclarationGenerator dump path=%s cases=52 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 48);
	REQUIRE(Cases.Num() == 52);
	CHECK(RejectIds.Num() == 4);

	int32 RejectCount = 0;
	int32 FaultCount = 0;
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
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(TEXT("~FMalformedDestructor(int InvalidParameter)")));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
		}
		else if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK(Cases[Index].ExpectedException == FString(TEXT("Divide by zero")));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
	}
	CHECK(RejectCount == 4);
	CHECK(FaultCount == 8);

	CHECK(Generator.BuildCaseSource(ProbeCaseId) == Generator.BuildCaseSource(ProbeCaseId));
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangDtorDeclarationImplicitScriptValueCompile()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangDtorDeclarationMalformed")));
	CHECK(CountOccurrences(Aggregate, TEXT("struct FImplicitValue\n{")) == 1);
	CHECK(CountOccurrences(Aggregate, TEXT("int RunDestructorDeclarationRecovery()")) == 1);

	FDtorDeclarationParams DefaultParams;
	CHECK(Generator.BuildDestructorDeclarationSource(DefaultParams).Contains(TEXT("int Entry()")));
	FDtorDeclarationParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildDestructorDeclarationSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildDestructorDeclarationSource(ProbeParams).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/DtorDeclarationGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		if (Expected.bFault)
		{
			CHECK(GeneratedBody.Contains(TEXT("1 / Zero")));
		}
		CHECK(CountOccurrences(Dump, FString::Printf(TEXT("// Case: %s\n"), *Expected.CaseId)) == 1);
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FDtorDeclarationParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildDestructorDeclarationSource(InvalidName).IsEmpty());
	FDtorDeclarationParams InvalidEnum = DefaultParams;
	InvalidEnum.Scenario = static_cast<EDtorDeclarationScenario>(13);
	CHECK(Generator.BuildDestructorDeclarationSource(InvalidEnum).IsEmpty());
	FDtorDeclarationParams RejectParams = DefaultParams;
	RejectParams.Scenario = EDtorDeclarationScenario::MalformedDestructor;
	CHECK(Generator.BuildDestructorDeclarationSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-FE-PROTOCOL-COMPLETE-EXACT-SINGLE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == 41);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: ")) == 52);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module\n")) == 4);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/DtorDeclarationGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("DtorDeclarationGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

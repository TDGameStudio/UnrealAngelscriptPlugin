#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestDtorPartialGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace DtorPartialGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	int32 Expected = 0;
	bool bFault = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-DTOR-PARTIAL-INDEPENDENT-BEFORE_ROOT-NORMAL");
static constexpr const TCHAR* ZeroCaseId = TEXT("LANG-DTOR-PARTIAL-INDEPENDENT-BEFORE_ROOT-NORMAL");

static int32 IndependentBoundary(const TCHAR* Boundary)
{
	if (FCString::Strcmp(Boundary, TEXT("BEFORE_ROOT")) == 0)
	{
		return 0;
	}
	if (FCString::Strcmp(Boundary, TEXT("ROOT_STARTED")) == 0)
	{
		return 1;
	}
	if (FCString::Strcmp(Boundary, TEXT("FIRST_OWNED")) == 0)
	{
		return 101;
	}
	if (FCString::Strcmp(Boundary, TEXT("MIDDLE_OWNED")) == 0)
	{
		return 303;
	}
	return 606;
}

static int32 IndependentExpected(const TCHAR* Topology, const TCHAR* Boundary, const TCHAR* Exit)
{
	if (FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0)
	{
		return 0;
	}
	const int32 Base = IndependentBoundary(Boundary);
	const bool bDuplicate = FCString::Strcmp(Boundary, TEXT("COMPLETE")) == 0
		&& (FCString::Strcmp(Topology, TEXT("COPY_TRANSFER")) == 0
			|| FCString::Strcmp(Topology, TEXT("ASSIGNMENT_TRANSFER")) == 0
			|| FCString::Strcmp(Topology, TEXT("REFERENCE_ALIAS")) == 0);
	return bDuplicate ? Base * 2 : Base;
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kTopologies[] = {
		TEXT("INDEPENDENT"), TEXT("NESTED_MEMBER"), TEXT("BASE_DERIVED"), TEXT("COPY_TRANSFER"),
		TEXT("ASSIGNMENT_TRANSFER"), TEXT("SELF_ASSIGNMENT"), TEXT("REFERENCE_ALIAS")};
	static const TCHAR* const kBoundaries[] = {
		TEXT("BEFORE_ROOT"), TEXT("ROOT_STARTED"), TEXT("FIRST_OWNED"), TEXT("MIDDLE_OWNED"),
		TEXT("ALL_OWNED"), TEXT("COMPLETE")};
	static const TCHAR* const kExits[] = {TEXT("NORMAL"), TEXT("EXCEPTION"), TEXT("ABORT"), TEXT("UNPREPARE")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(168);
	for (int32 Index = 0; Index < 168; ++Index)
	{
		const TCHAR* const Topology = kTopologies[Index / 24];
		const TCHAR* const Boundary = kBoundaries[(Index / 4) % 6];
		const TCHAR* const Exit = kExits[Index % 4];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-DTOR-PARTIAL-%s-%s-%s"), Topology, Boundary, Exit);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bFault = FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0;
		Cell.Expected = IndependentExpected(Topology, Boundary, Exit);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.DtorPartialGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][DtorPartialGenerator]")
{
	using namespace DtorPartialGeneratorTestHelpers;

	using AngelscriptTest::Generate::EDtorPartialTopology;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FDtorPartialGenerator;
	using AngelscriptTest::Generate::FDtorPartialParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FDtorPartialGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-DTOR-PARTIAL")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangDtorPartialIndependentBeforeRootNormal")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("DtorPartialGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("DtorPartialGenerator dump path=%s cases=168 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 168);
	REQUIRE(Cases.Num() == 168);

	int32 FaultCount = 0;
	int32 ZeroCount = 0;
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
			if (Expected.Expected == 0)
			{
				++ZeroCount;
			}
		}
	}
	CHECK(FaultCount == 42);
	CHECK(ZeroCount > 0);

	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangDtorPartialIndependentBeforeRootNormal()")));
	CHECK(CountOccurrences(Aggregate, TEXT("class FPartialNestedOwner\n{")) == 1);
	CHECK(CountOccurrences(Aggregate, TEXT("int RunDestructorPartialRecovery()")) == 1);

	FDtorPartialParams DefaultParams;
	CHECK(Generator.BuildDestructorPartialSource(DefaultParams).Contains(TEXT("int Entry()")));
	FDtorPartialParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildDestructorPartialSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/DtorPartialGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(TEXT("ReachDestructorPartialBoundary")));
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

	FDtorPartialParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildDestructorPartialSource(InvalidName).IsEmpty());
	FDtorPartialParams InvalidEnum = DefaultParams;
	InvalidEnum.Topology = static_cast<EDtorPartialTopology>(7);
	CHECK(Generator.BuildDestructorPartialSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-DTOR-DECLARATION-IMPLICIT_SCRIPT_VALUE-COMPILE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);
	CHECK(Generator.GetExpected(ZeroCaseId) == 0);
	bool bFoundZero = false;
	for (const FGeneratedCaseInfo& Info : Cases)
	{
		if (Info.CaseId == ZeroCaseId)
		{
			bFoundZero = true;
			CHECK(Info.ExpectedReturn.IsSet());
			CHECK(Info.ExpectedReturn.Get(MIN_int32) == 0);
		}
	}
	CHECK(bFoundZero);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: ")) == 168);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/DtorPartialGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("DtorPartialGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

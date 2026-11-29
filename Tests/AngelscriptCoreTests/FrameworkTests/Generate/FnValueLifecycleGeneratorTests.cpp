#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnValueLifecycleGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnValueLifecycleGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bFault = false;
	FString Exception;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-VALUE-LIFECYCLE-NONE-ZERO-VALUE_ARGUMENT");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

static FString IndependentNeedle(const TCHAR* Failure, const TCHAR* Initialized, const TCHAR* Transfer)
{
	if (FCString::Strcmp(Initialized, TEXT("MANY")) == 0)
	{
		return TEXT("Initialized3(103)");
	}
	if (FCString::Strcmp(Initialized, TEXT("ONE")) == 0)
	{
		return TEXT("Initialized0(100)");
	}
	if (FCString::Strcmp(Failure, TEXT("ARGUMENT_EVALUATION")) == 0)
	{
		return TEXT("1 / Zero");
	}
	if (FCString::Strcmp(Failure, TEXT("BODY")) == 0)
	{
		return FCString::Strcmp(Transfer, TEXT("VALUE_ARGUMENT")) == 0
			? TEXT("ConsumeValueArgument(FNativeCaseValue(41), 0)")
			: TEXT("ProduceReturnValue(41, 0, false)");
	}
	if (FCString::Strcmp(Failure, TEXT("RETURN_CONSTRUCTION")) == 0)
	{
		return FCString::Strcmp(Transfer, TEXT("VALUE_ARGUMENT")) == 0
			? TEXT("ProduceArgumentValue(41, true)")
			: TEXT("ProduceReturnValue(41, 1, true)");
	}
	return FCString::Strcmp(Transfer, TEXT("VALUE_ARGUMENT")) == 0
		? TEXT("ProduceArgumentValue(41, false)")
		: TEXT("ProduceReturnValue(41, 1, false)");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kFailures[] = {
		TEXT("NONE"), TEXT("ARGUMENT_EVALUATION"), TEXT("BODY"), TEXT("RETURN_CONSTRUCTION")};
	static const TCHAR* const kInitialized[] = {TEXT("ZERO"), TEXT("ONE"), TEXT("MANY")};
	static const TCHAR* const kTransfers[] = {TEXT("VALUE_ARGUMENT"), TEXT("VALUE_RETURN")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(24);
	for (int32 Index = 0; Index < 24; ++Index)
	{
		const TCHAR* const Failure = kFailures[Index / 6];
		const TCHAR* const Initialized = kInitialized[(Index / 2) % 3];
		const TCHAR* const Transfer = kTransfers[Index % 2];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-FN-VALUE-LIFECYCLE-%s-%s-%s"), Failure, Initialized, Transfer);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bFault = FCString::Strcmp(Failure, TEXT("NONE")) != 0;
		Cell.Expected = Cell.bFault ? 0 : 41;
		Cell.Exception = FCString::Strcmp(Failure, TEXT("RETURN_CONSTRUCTION")) == 0
			? TEXT("Native case value copy construction fault")
			: TEXT("Divide by zero");
		Cell.Needle = IndependentNeedle(Failure, Initialized, Transfer);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnValueLifecycleGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnValueLifecycleGenerator]")
{
	using namespace FnValueLifecycleGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnValueLifecycleFailure;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnValueLifecycleGenerator;
	using AngelscriptTest::Generate::FFnValueLifecycleParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnValueLifecycleGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-VALUE-LIFECYCLE")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnValueLifecycleNoneZeroValueArgument")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnValueLifecycleGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnValueLifecycleGenerator dump path=%s cases=24 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 24);
	REQUIRE(Cases.Num() == 24);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(CountOccurrences(Aggregate, TEXT("int CleanAfterValueLifecycle()")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnValueLifecycleGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 FaultCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		CHECK(Cases[Index].bLimitedObservation);
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("FNativeCaseValue")));
		if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK(Cases[Index].ExpectedException == Expected.Exception);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
		}
		else
		{
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == 41);
			CHECK(Generator.GetExpected(Expected.CaseId) == 41);
		}
		const FString Isolated = Generator.BuildCaseSource(Expected.CaseId);
		CHECK(Isolated.Contains(Expected.Needle));
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}
	CHECK(FaultCount == 18);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangFnValueLifecycleNoneZeroValueArgument()")));

	FFnValueLifecycleParams DefaultParams;
	CHECK(Generator.BuildSource(DefaultParams).Contains(TEXT("int Entry()")));
	FFnValueLifecycleParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildSource(ProbeParams).Contains(TEXT("int Entry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildSource(ProbeParams).IsEmpty());
	FFnValueLifecycleParams InvalidEnum = DefaultParams;
	InvalidEnum.Failure = static_cast<EFnValueLifecycleFailure>(4);
	CHECK(Generator.BuildSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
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
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-VALUE-LIFECYCLE-")) == 24);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		FString AggregateBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
		CHECK(DumpBody == AggregateBody);
	}
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnValueLifecycleGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnValueLifecycleGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestCtorOrderFailureGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace CtorOrderFailureGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bFault = false;
	bool bLimited = false;
};

static constexpr const TCHAR* ProbeCaseId =
	TEXT("LANG-CTOR-ORDER-FAILURE-NONE-FLAT_MEMBERS-VALUES");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static FString Compact(const TCHAR* Token)
{
	FString Text(Token);
	Text.ReplaceInline(TEXT("_"), TEXT(""));
	return Text;
}

static FString IndependentNeedle(const TCHAR* Failure, const TCHAR* Depth)
{
	return FString::Printf(
		TEXT("FCtorFailGraph%s%s"),
		*Compact(Failure),
		*Compact(Depth));
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kFailures[] = {
		TEXT("NONE"), TEXT("BASE"), TEXT("MEMBER_FIRST"), TEXT("MEMBER_MIDDLE"),
		TEXT("MEMBER_LAST"), TEXT("DERIVED_BODY"), TEXT("COPY"), TEXT("CONVERSION")};
	static const TCHAR* const kDepths[] = {
		TEXT("FLAT_MEMBERS"), TEXT("NESTED_MEMBERS"), TEXT("DEEP_NESTED_MEMBERS"),
		TEXT("BASE_AND_DERIVED_MEMBERS")};
	static const TCHAR* const kObservations[] = {
		TEXT("VALUES"), TEXT("EVENT_ORDER"), TEXT("CLEANUP"), TEXT("CONTEXT_REUSE")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(128);
	for (int32 Index = 0; Index < 128; ++Index)
	{
		const TCHAR* const Failure = kFailures[Index / 16];
		const TCHAR* const Depth = kDepths[(Index / 4) % 4];
		const TCHAR* const Observation = kObservations[Index % 4];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CTOR-ORDER-FAILURE-%s-%s-%s"), Failure, Depth, Observation);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bFault = FCString::Strcmp(Failure, TEXT("NONE")) != 0;
		Cell.bLimited = FCString::Strcmp(Observation, TEXT("VALUES")) != 0;
		Cell.Expected = Cell.bFault ? 0 : 150;
		Cell.Needle = IndependentNeedle(Failure, Depth);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.CtorOrderFailureGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][CtorOrderFailureGenerator]")
{
	using namespace CtorOrderFailureGeneratorTestHelpers;

	using AngelscriptTest::Generate::ECtorOrderFailureDepth;
	using AngelscriptTest::Generate::ECtorOrderFailureFailure;
	using AngelscriptTest::Generate::ECtorOrderFailureObservation;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FCtorOrderFailureGenerator;
	using AngelscriptTest::Generate::FCtorOrderFailureParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FCtorOrderFailureGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CTOR-ORDER-FAILURE")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangCtorOrderFailureNoneFlatMembersValues")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("CtorOrderFailureGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("CtorOrderFailureGenerator dump path=%s cases=128 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 128);
	REQUIRE(Cases.Num() == 128);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangCtorOrderFailureNoneFlatMembersValues()")));
	CHECK(Aggregate.Contains(TEXT("int Trigger = 1 / 0;")));
	CHECK(CountOccurrences(Aggregate, TEXT("void RecordConstructorFailureBegin(int Stage)")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/CtorOrderFailureGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 FaultCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("constructor-failure")));
		CHECK(Cases[Index].bLimitedObservation == Expected.bLimited);
		CHECK(Aggregate.Contains(Expected.Needle));
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedException == FString(TEXT("Divide by zero")));
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
		}
		else
		{
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == 150);
			CHECK(Generator.GetExpected(Expected.CaseId) == 150);
			CHECK(Cases[Index].ExpectedException.IsEmpty());
		}
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}
	CHECK(FaultCount == 112);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);

	FCtorOrderFailureParams DefaultParams;
	CHECK(Generator.BuildConstructorFailureSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildConstructorFailureSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildConstructorFailureSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Failure = static_cast<ECtorOrderFailureFailure>(8);
	CHECK(Generator.BuildConstructorFailureSource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == 150);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CTOR-ORDER-FAILURE-")) == 128);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 0);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/CtorOrderFailureGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("CtorOrderFailureGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

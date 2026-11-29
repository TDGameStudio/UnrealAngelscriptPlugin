#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnRecursionGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnRecursionGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bFault = false;
	bool bReject = false;
	bool bHost = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-RECURSION-ZERO-RETURN-PRIMITIVE");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

static int32 IndependentDepth(const TCHAR* Depth, const TCHAR* Outcome)
{
	if (FCString::Strcmp(Depth, TEXT("ONE")) == 0)
	{
		return 1;
	}
	if (FCString::Strcmp(Depth, TEXT("EIGHT")) == 0)
	{
		return 8;
	}
	if (FCString::Strcmp(Depth, TEXT("CONFIGURED_LIMIT")) == 0)
	{
		return FCString::Strcmp(Outcome, TEXT("EXCEPTION")) == 0 ? 13 : 11;
	}
	return 0;
}

static FString IndependentNeedle(const TCHAR* Depth, const TCHAR* Outcome, const TCHAR* Type)
{
	if (FCString::Strcmp(Depth, TEXT("EIGHT")) == 0 || FCString::Strcmp(Depth, TEXT("CONFIGURED_LIMIT")) == 0)
	{
		return TEXT("int RecurseB");
	}
	if (FCString::Strcmp(Outcome, TEXT("EXCEPTION")) == 0)
	{
		return TEXT("return 1 / Zero;");
	}
	if (FCString::Strcmp(Type, TEXT("VALUE_OBJECT")) == 0)
	{
		return TEXT("return Value.Value;");
	}
	if (FCString::Strcmp(Type, TEXT("REFERENCE_OBJECT")) == 0)
	{
		return TEXT("return Accumulator;");
	}
	return TEXT("return Value;");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kDepths[] = {TEXT("ZERO"), TEXT("ONE"), TEXT("EIGHT"), TEXT("CONFIGURED_LIMIT")};
	static const TCHAR* const kOutcomes[] = {TEXT("RETURN"), TEXT("EXCEPTION")};
	static const TCHAR* const kTypes[] = {TEXT("PRIMITIVE"), TEXT("VALUE_OBJECT"), TEXT("REFERENCE_OBJECT")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(24);
	for (int32 Index = 0; Index < 24; ++Index)
	{
		const TCHAR* const Depth = kDepths[Index / 6];
		const TCHAR* const Outcome = kOutcomes[(Index / 3) % 2];
		const TCHAR* const Type = kTypes[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FN-RECURSION-%s-%s-%s"), Depth, Outcome, Type);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = FCString::Strcmp(Depth, TEXT("EIGHT")) == 0
			|| FCString::Strcmp(Depth, TEXT("CONFIGURED_LIMIT")) == 0;
		Cell.bFault = !Cell.bReject && FCString::Strcmp(Outcome, TEXT("EXCEPTION")) == 0;
		Cell.Expected = (Cell.bReject || Cell.bFault) ? 0 : 1 + IndependentDepth(Depth, Outcome);
		Cell.Needle = IndependentNeedle(Depth, Outcome, Type);
		Cell.bHost = FCString::Strcmp(Type, TEXT("PRIMITIVE")) != 0;
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnRecursionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnRecursionGenerator]")
{
	using namespace FnRecursionGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnRecursionDepth;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnRecursionGenerator;
	using AngelscriptTest::Generate::FFnRecursionParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnRecursionGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-RECURSION")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnRecursionZeroReturnPrimitive")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnRecursionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnRecursionGenerator dump path=%s cases=24 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 12);
	REQUIRE(Cases.Num() == 24);
	CHECK(RejectIds.Num() == 12);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(CountOccurrences(Aggregate, TEXT("int CleanAfterRecursion()")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnRecursionGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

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
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			if (Expected.bFault)
			{
				++FaultCount;
				CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
				CHECK(Cases[Index].ExpectedException == FString(TEXT("Divide by zero")));
				CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
				CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			}
			else
			{
				CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
				CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
				CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			}
			CHECK(Cases[Index].Execution == (Expected.bHost
				? EGeneratedCaseExecution::RequiresHostSetup
				: EGeneratedCaseExecution::Standalone));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			const FString Isolated = Generator.BuildCaseSource(Expected.CaseId);
			CHECK(Isolated.Contains(Expected.Needle));
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 12);
	CHECK(FaultCount == 6);

	FFnRecursionParams DefaultParams;
	CHECK(Generator.BuildRecursionSource(DefaultParams).Contains(TEXT("int Entry()")));
	FFnRecursionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildRecursionSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildRecursionSource(ProbeParams).Contains(TEXT("int Entry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildRecursionSource(ProbeParams).IsEmpty());
	FFnRecursionParams InvalidEnum = DefaultParams;
	InvalidEnum.Depth = static_cast<EFnRecursionDepth>(4);
	CHECK(Generator.BuildRecursionSource(InvalidEnum).IsEmpty());
	FFnRecursionParams RejectParams = DefaultParams;
	RejectParams.Depth = EFnRecursionDepth::Eight;
	CHECK(Generator.BuildRecursionSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.BuildRejectSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == 1);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-RECURSION-")) == 24);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 12);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		if (!Expected.bReject)
		{
			FString AggregateBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
			CHECK(DumpBody == AggregateBody);
		}
	}
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnRecursionGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnRecursionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

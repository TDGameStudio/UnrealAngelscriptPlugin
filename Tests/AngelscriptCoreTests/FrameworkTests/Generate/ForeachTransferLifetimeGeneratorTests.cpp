#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestForeachTransferLifetimeGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ForeachTransferLifetimeGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bFault = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FE-TRANSFER-LIFETIME-COMPLETE-SINGLE-PRIMITIVE_VALUE");

static int32 IndependentVisit(const TCHAR* Transfer, const int32 Limit)
{
	if (FCString::Strcmp(Transfer, TEXT("RETURN")) == 0
		|| FCString::Strcmp(Transfer, TEXT("EXCEPTION")) == 0
		|| FCString::Strcmp(Transfer, TEXT("BREAK_FIRST")) == 0)
	{
		return Limit < 1 ? Limit : 1;
	}
	if (FCString::Strcmp(Transfer, TEXT("BREAK_MIDDLE")) == 0)
	{
		return Limit < 2 ? Limit : 2;
	}
	return Limit;
}

static int32 IndependentExpected(const TCHAR* Transfer, const TCHAR* Nesting)
{
	if (FCString::Strcmp(Transfer, TEXT("EXCEPTION")) == 0)
	{
		return 0;
	}
	const int32 InnerLimit = FCString::Strcmp(Nesting, TEXT("NESTED_DISTINCT")) == 0 ? 2 : 3;
	const int32 InnerVisits = IndependentVisit(Transfer, InnerLimit);
	const bool bStops = FCString::Strcmp(Transfer, TEXT("RETURN")) == 0;
	if (FCString::Strcmp(Nesting, TEXT("SINGLE")) == 0)
	{
		return InnerVisits;
	}
	if (FCString::Strcmp(Nesting, TEXT("NESTED_SAME")) == 0
		|| FCString::Strcmp(Nesting, TEXT("NESTED_DISTINCT")) == 0)
	{
		const int32 Outer = bStops ? 1 : 3;
		return Outer * 100 + Outer * InnerVisits;
	}
	const int32 Outer = bStops ? 1 : 2;
	return Outer * 10 + Outer * InnerVisits;
}

static FString IndependentNeedle(const TCHAR* Nesting)
{
	if (FCString::Strcmp(Nesting, TEXT("INSIDE_FOR")) == 0)
	{
		return TEXT("for (int OuterIndex = 0; OuterIndex < 2; ++OuterIndex)");
	}
	if (FCString::Strcmp(Nesting, TEXT("NESTED_DISTINCT")) == 0)
	{
		return TEXT("OtherRange");
	}
	if (FCString::Strcmp(Nesting, TEXT("NESTED_SAME")) == 0)
	{
		return TEXT("Trace += 100;");
	}
	return TEXT("foreach (");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kTransfers[] = {
		TEXT("COMPLETE"), TEXT("BREAK_FIRST"), TEXT("BREAK_MIDDLE"), TEXT("CONTINUE_FIRST"),
		TEXT("CONTINUE_MIDDLE"), TEXT("RETURN"), TEXT("EXCEPTION")};
	static const TCHAR* const kNestings[] = {
		TEXT("SINGLE"), TEXT("NESTED_SAME"), TEXT("NESTED_DISTINCT"), TEXT("INSIDE_FOR")};
	static const TCHAR* const kElements[] = {
		TEXT("PRIMITIVE_VALUE"), TEXT("VALUE_OBJECT_COPY"), TEXT("VALUE_OBJECT_CONST_REF")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(84);
	for (int32 Index = 0; Index < 84; ++Index)
	{
		const TCHAR* const Transfer = kTransfers[Index / 12];
		const TCHAR* const Nesting = kNestings[(Index / 3) % 4];
		const TCHAR* const Element = kElements[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-FE-TRANSFER-LIFETIME-%s-%s-%s"), Transfer, Nesting, Element);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = IndependentNeedle(Nesting);
		Cell.bFault = FCString::Strcmp(Transfer, TEXT("EXCEPTION")) == 0;
		Cell.Expected = IndependentExpected(Transfer, Nesting);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ForeachTransferLifetimeGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ForeachTransferLifetimeGenerator]")
{
	using namespace ForeachTransferLifetimeGeneratorTestHelpers;

	using AngelscriptTest::Generate::EForeachLifetimeTransfer;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FForeachTransferLifetimeGenerator;
	using AngelscriptTest::Generate::FForeachTransferLifetimeParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FForeachTransferLifetimeGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FE-TRANSFER-LIFETIME")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFeTransferLifetimeCompleteSinglePrimitiveValue")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ForeachTransferLifetimeGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ForeachTransferLifetimeGenerator dump path=%s cases=84 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 84);
	REQUIRE(Cases.Num() == 84);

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
	CHECK(FaultCount == 12);

	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangFeTransferLifetimeCompleteSinglePrimitiveValue()")));

	FForeachTransferLifetimeParams DefaultParams;
	CHECK(Generator.BuildTransferSource(DefaultParams).Contains(TEXT("int Entry()")));
	FForeachTransferLifetimeParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildTransferSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ForeachTransferLifetimeGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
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

	FForeachTransferLifetimeParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildTransferSource(InvalidName).IsEmpty());
	FForeachTransferLifetimeParams InvalidEnum = DefaultParams;
	InvalidEnum.Transfer = static_cast<EForeachLifetimeTransfer>(7);
	CHECK(Generator.BuildTransferSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-FE-STRUCTURAL-MUTATION-ONE-STABLE-PRIMITIVE_VALUE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: ")) == 84);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ForeachTransferLifetimeGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ForeachTransferLifetimeGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

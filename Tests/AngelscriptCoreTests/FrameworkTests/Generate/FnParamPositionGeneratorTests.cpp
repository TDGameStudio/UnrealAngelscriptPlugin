#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnParamPositionGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnParamPositionGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	bool bHost = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-PARAM-POSITION-VALUE-FIRST-INT8");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

static FString IndependentNeedle(const TCHAR* Direction, const TCHAR* Position, const TCHAR* Type)
{
	if (FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0)
	{
		return TEXT("FNativeCaseValue");
	}
	if (FCString::Strcmp(Type, TEXT("BOOL")) == 0
		&& FCString::Strcmp(Direction, TEXT("INOUT")) == 0)
	{
		return TEXT("Target == false");
	}
	if (FCString::Strcmp(Position, TEXT("FIRST")) == 0)
	{
		return TEXT("Target, 202, 303");
	}
	if (FCString::Strcmp(Position, TEXT("MIDDLE")) == 0)
	{
		return TEXT("101, Target, 303");
	}
	return TEXT("101, 202, Target");
}

static bool HasExtractableEntry(const FString& Source, const FString& EntryName)
{
	const FString Header = FString::Printf(TEXT("int %s()"), *EntryName);
	return Source.StartsWith(Header) || Source.Contains(TEXT("\n") + Header);
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kDirections[] = {TEXT("VALUE"), TEXT("IN"), TEXT("OUT"), TEXT("INOUT")};
	static const TCHAR* const kPositions[] = {TEXT("FIRST"), TEXT("MIDDLE"), TEXT("LAST")};
	static const TCHAR* const kTypes[] = {
		TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"),
		TEXT("UINT8"), TEXT("UINT16"), TEXT("UINT"), TEXT("UINT64"),
		TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("BOOL"), TEXT("ENUM"),
		TEXT("TYPEDEF"), TEXT("SCRIPT_VALUE"), TEXT("NATIVE_VALUE")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(180);
	for (int32 Index = 0; Index < 180; ++Index)
	{
		const TCHAR* const Direction = kDirections[Index / 45];
		const TCHAR* const Position = kPositions[(Index / 15) % 3];
		const TCHAR* const Type = kTypes[Index % 15];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FN-PARAM-POSITION-%s-%s-%s"), Direction, Position, Type);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = IndependentNeedle(Direction, Position, Type);
		Cell.bHost = FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0
			|| FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0;
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnParamPositionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnParamPositionGenerator]")
{
	using namespace FnParamPositionGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnParamPositionDirection;
	using AngelscriptTest::Generate::EFnParamPositionPosition;
	using AngelscriptTest::Generate::EFnParamPositionType;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnParamPositionGenerator;
	using AngelscriptTest::Generate::FFnParamPositionParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnParamPositionGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-PARAM-POSITION")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnParamPositionValueFirstInt8")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnParamPositionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnParamPositionGenerator dump path=%s cases=180 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 180);
	REQUIRE(Cases.Num() == 180);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(CountOccurrences(Aggregate, TEXT("enum ENativeCaseEnum")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnParamPositionGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == 1);
		CHECK(Generator.GetExpected(Expected.CaseId) == 1);
		CHECK(Cases[Index].Execution == (Expected.bHost
			? EGeneratedCaseExecution::RequiresHostSetup
			: EGeneratedCaseExecution::Standalone));
		const FString Isolated = Generator.BuildCaseSource(Expected.CaseId);
		CHECK(Isolated.Contains(Expected.Needle));
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		if (HasExtractableEntry(Representative, Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FFnParamPositionParams DefaultParams;
	CHECK(Generator.BuildParameterPositionSource(DefaultParams).Contains(TEXT("int Entry()")));
	FFnParamPositionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildParameterPositionSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildParameterPositionSource(ProbeParams).IsEmpty());
	FFnParamPositionParams InvalidEnum = DefaultParams;
	InvalidEnum.Position = static_cast<EFnParamPositionPosition>(3);
	CHECK(Generator.BuildParameterPositionSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-PARAM-POSITION-")) == 180);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnParamPositionGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnParamPositionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

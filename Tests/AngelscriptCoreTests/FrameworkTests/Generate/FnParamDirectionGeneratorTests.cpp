#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnParamDirectionGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnParamDirectionGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	bool bHost = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-PARAM-DIRECTION-VALUE-INT8");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

static FString IndependentNeedle(const TCHAR* Direction, const TCHAR* Type)
{
	if (FCString::Strcmp(Direction, TEXT("OUT")) == 0)
	{
		return TEXT("& out");
	}
	if (FCString::Strcmp(Direction, TEXT("INOUT")) == 0)
	{
		return TEXT("& inout");
	}
	if (FCString::Strcmp(Direction, TEXT("IN")) == 0)
	{
		return TEXT("& in Value");
	}
	if (FCString::Strcmp(Type, TEXT("SCRIPT_VALUE")) == 0)
	{
		return TEXT("FScriptCaseValue");
	}
	if (FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0)
	{
		return TEXT("FNativeCaseValue");
	}
	if (FCString::Strcmp(Type, TEXT("FLOAT32")) == 0)
	{
		return TEXT("float32");
	}
	if (FCString::Strcmp(Type, TEXT("FLOAT64")) == 0)
	{
		return TEXT("float64");
	}
	if (FCString::Strcmp(Type, TEXT("BOOL")) == 0)
	{
		return TEXT("Value == true");
	}
	if (FCString::Strcmp(Type, TEXT("ENUM")) == 0)
	{
		return TEXT("ENativeCaseEnum::One");
	}
	if (FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0)
	{
		return TEXT("NativeCaseAlias(1)");
	}
	return TEXT("Value == 1");
}

static bool HasExtractableEntry(const FString& Source, const FString& EntryName)
{
	const FString Header = FString::Printf(TEXT("int %s()"), *EntryName);
	return Source.StartsWith(Header) || Source.Contains(TEXT("\n") + Header);
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kDirections[] = {TEXT("VALUE"), TEXT("IN"), TEXT("OUT"), TEXT("INOUT")};
	static const TCHAR* const kTypes[] = {
		TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"),
		TEXT("UINT8"), TEXT("UINT16"), TEXT("UINT"), TEXT("UINT64"),
		TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("BOOL"), TEXT("ENUM"),
		TEXT("TYPEDEF"), TEXT("SCRIPT_VALUE"), TEXT("NATIVE_VALUE")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(60);
	for (int32 Index = 0; Index < 60; ++Index)
	{
		const TCHAR* const Direction = kDirections[Index / 15];
		const TCHAR* const Type = kTypes[Index % 15];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FN-PARAM-DIRECTION-%s-%s"), Direction, Type);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = IndependentNeedle(Direction, Type);
		Cell.bHost = FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0
			|| FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0;
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnParamDirectionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnParamDirectionGenerator]")
{
	using namespace FnParamDirectionGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnParamDirectionDirection;
	using AngelscriptTest::Generate::EFnParamDirectionType;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnParamDirectionGenerator;
	using AngelscriptTest::Generate::FFnParamDirectionParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnParamDirectionGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-PARAM-DIRECTION")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnParamDirectionValueInt8")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnParamDirectionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnParamDirectionGenerator dump path=%s cases=60 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 60);
	REQUIRE(Cases.Num() == 60);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(CountOccurrences(Aggregate, TEXT("struct FScriptCaseValue")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnParamDirectionGenerator/RepresentativeSources.as"));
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
		if (HasExtractableEntry(Representative, Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FFnParamDirectionParams DefaultParams;
	CHECK(Generator.BuildParameterDirectionSource(DefaultParams).Contains(TEXT("int Entry()")));
	FFnParamDirectionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildParameterDirectionSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildParameterDirectionSource(ProbeParams).IsEmpty());
	FFnParamDirectionParams InvalidEnum = DefaultParams;
	InvalidEnum.Direction = static_cast<EFnParamDirectionDirection>(4);
	CHECK(Generator.BuildParameterDirectionSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-PARAM-DIRECTION-")) == 60);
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
		TEXT("C:/no-such-root/FnParamDirectionGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnParamDirectionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

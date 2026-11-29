#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestConvFloat64ToFloat32RangeGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ConvFloat64ToFloat32RangeGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString ValueNeedle;
	FString FormNeedle;
	int32 Expected = 0;
};

static constexpr const TCHAR* ProbeCaseId =
	TEXT("LANG-CONV-FLOAT64-TO-FLOAT32-RANGE-ASSIGNMENT-ABOVE_TARGET_MAX");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CONV-ABI-FLOAT-FLOAT32-ARGUMENT");

static int32 IndependentExpected(const TCHAR* Boundary)
{
	return FCString::Strcmp(Boundary, TEXT("ABOVE_TARGET_MAX")) == 0
		? static_cast<int32>(0x7F800000u)
		: static_cast<int32>(0xFF800000u);
}

static FString IndependentValueNeedle(const TCHAR* Boundary)
{
	return FCString::Strcmp(Boundary, TEXT("ABOVE_TARGET_MAX")) == 0
		? TEXT("float SourceValue = 6.805646932e+38;")
		: TEXT("float SourceValue = -6.805646932e+38;");
}

static FString IndependentFormNeedle(const TCHAR* Form)
{
	if (FCString::Strcmp(Form, TEXT("ASSIGNMENT")) == 0)
	{
		return TEXT("Converted = SourceValue;");
	}
	if (FCString::Strcmp(Form, TEXT("ARGUMENT")) == 0)
	{
		return TEXT("PassNumericBoundaryTargetFloat32(SourceValue);");
	}
	if (FCString::Strcmp(Form, TEXT("RETURN")) == 0)
	{
		return TEXT("ReturnNumericBoundaryTargetFloat64Float32(SourceValue);");
	}
	return TEXT("float32 Converted = float32(SourceValue);");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kForms[] = {
		TEXT("ASSIGNMENT"), TEXT("ARGUMENT"), TEXT("RETURN"), TEXT("EXPLICIT_CAST")};
	static const TCHAR* const kBoundaries[] = {TEXT("ABOVE_TARGET_MAX"), TEXT("BELOW_TARGET_MIN")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(8);
	for (int32 Index = 0; Index < 8; ++Index)
	{
		const TCHAR* const Form = kForms[Index / 2];
		const TCHAR* const Boundary = kBoundaries[Index % 2];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CONV-FLOAT64-TO-FLOAT32-RANGE-%s-%s"), Form, Boundary);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Expected = IndependentExpected(Boundary);
		Cell.ValueNeedle = IndependentValueNeedle(Boundary);
		Cell.FormNeedle = IndependentFormNeedle(Form);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ConvFloat64ToFloat32RangeGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ConvFloat64ToFloat32RangeGenerator]")
{
	using namespace ConvFloat64ToFloat32RangeGeneratorTestHelpers;

	using AngelscriptTest::Generate::EConvFloat64ToFloat32RangeBoundaryDirection;
	using AngelscriptTest::Generate::EConvFloat64ToFloat32RangeForm;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FConvFloat64ToFloat32RangeGenerator;
	using AngelscriptTest::Generate::FConvFloat64ToFloat32RangeParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FConvFloat64ToFloat32RangeGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CONV-FLOAT64-TO-FLOAT32-RANGE")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangConvFloat64ToFloat32RangeAssignmentAboveTargetMax")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ConvFloat64ToFloat32RangeGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ConvFloat64ToFloat32RangeGenerator dump path=%s cases=8 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 8);
	REQUIRE(Cases.Num() == 8);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ConvFloat64ToFloat32RangeGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
		CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("ObserveFloat32Bits")));
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.ValueNeedle));
		CHECK(GeneratedBody.Contains(Expected.FormNeedle));
		CHECK(GeneratedBody.Contains(TEXT("return ObserveFloat32Bits(Converted);")));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FConvFloat64ToFloat32RangeParams DefaultParams;
	CHECK(Generator.BuildNumericBoundaryConversionSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildNumericBoundaryConversionSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildNumericBoundaryConversionSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Form = static_cast<EConvFloat64ToFloat32RangeForm>(4);
	CHECK(Generator.BuildNumericBoundaryConversionSource(DefaultParams).IsEmpty());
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
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CONV-FLOAT64-TO-FLOAT32-RANGE-")) == 8);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ConvFloat64ToFloat32RangeGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ConvFloat64ToFloat32RangeGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

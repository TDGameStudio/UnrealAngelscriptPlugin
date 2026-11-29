#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestForeachStructuralMutationGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ForeachStructuralMutationGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FE-STRUCTURAL-MUTATION-ONE-STABLE-PRIMITIVE_VALUE");

static int32 IndependentSize(const TCHAR* Size)
{
	if (FCString::Strcmp(Size, TEXT("ONE")) == 0)
	{
		return 1;
	}
	if (FCString::Strcmp(Size, TEXT("TWO")) == 0)
	{
		return 2;
	}
	return 4;
}

static int32 IndependentExpected(const TCHAR* Size, const TCHAR* Mutation)
{
	const int32 Count = IndependentSize(Size);
	if (FCString::Strcmp(Mutation, TEXT("STABLE")) == 0)
	{
		return Count;
	}
	if (FCString::Strcmp(Mutation, TEXT("SHRINK_FIRST")) == 0
		|| FCString::Strcmp(Mutation, TEXT("CLEAR_AFTER_FIRST")) == 0)
	{
		return Count < 1 ? Count : 1;
	}
	return Count < 2 ? Count : 2;
}

static FString IndependentNeedle(const TCHAR* Mutation)
{
	if (FCString::Strcmp(Mutation, TEXT("SHRINK_FIRST")) == 0)
	{
		return TEXT("Range.Native.Count = 1;");
	}
	if (FCString::Strcmp(Mutation, TEXT("SHRINK_MIDDLE")) == 0)
	{
		return TEXT("Range.Native.Count = 2;");
	}
	if (FCString::Strcmp(Mutation, TEXT("CLEAR_AFTER_FIRST")) == 0)
	{
		return TEXT("Range.Native.Count = 0;");
	}
	return TEXT("Trace += 1;");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kSizes[] = {TEXT("ONE"), TEXT("TWO"), TEXT("MANY")};
	static const TCHAR* const kMutations[] = {
		TEXT("STABLE"), TEXT("SHRINK_FIRST"), TEXT("SHRINK_MIDDLE"), TEXT("CLEAR_AFTER_FIRST")};
	static const TCHAR* const kElements[] = {
		TEXT("PRIMITIVE_VALUE"), TEXT("VALUE_OBJECT_COPY"), TEXT("VALUE_OBJECT_CONST_REF")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(36);
	for (int32 Index = 0; Index < 36; ++Index)
	{
		const TCHAR* const Size = kSizes[Index / 12];
		const TCHAR* const Mutation = kMutations[(Index / 3) % 4];
		const TCHAR* const Element = kElements[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-FE-STRUCTURAL-MUTATION-%s-%s-%s"), Size, Mutation, Element);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = IndependentNeedle(Mutation);
		Cell.Expected = IndependentExpected(Size, Mutation);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ForeachStructuralMutationGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ForeachStructuralMutationGenerator]")
{
	using namespace ForeachStructuralMutationGeneratorTestHelpers;

	using AngelscriptTest::Generate::EForeachMutationSize;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FForeachStructuralMutationGenerator;
	using AngelscriptTest::Generate::FForeachStructuralMutationParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FForeachStructuralMutationGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FE-STRUCTURAL-MUTATION")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFeStructuralMutationOneStablePrimitiveValue")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ForeachStructuralMutationGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ForeachStructuralMutationGenerator dump path=%s cases=36 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 36);
	REQUIRE(Cases.Num() == 36);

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
	}

	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangFeStructuralMutationOneStablePrimitiveValue()")));

	FForeachStructuralMutationParams DefaultParams;
	CHECK(Generator.BuildStructuralMutationSource(DefaultParams).Contains(TEXT("int Entry()")));
	FForeachStructuralMutationParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildStructuralMutationSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ForeachStructuralMutationGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		CHECK(CountOccurrences(Dump, FString::Printf(TEXT("// Case: %s\n"), *Expected.CaseId)) == 1);
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FForeachStructuralMutationParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildStructuralMutationSource(InvalidName).IsEmpty());
	FForeachStructuralMutationParams InvalidEnum = DefaultParams;
	InvalidEnum.Size = static_cast<EForeachMutationSize>(3);
	CHECK(Generator.BuildStructuralMutationSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-FE-TRANSFER-LIFETIME-COMPLETE-SINGLE-PRIMITIVE_VALUE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: ")) == 36);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ForeachStructuralMutationGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ForeachStructuralMutationGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

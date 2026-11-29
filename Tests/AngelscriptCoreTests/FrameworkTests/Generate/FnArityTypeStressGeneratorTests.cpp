#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnArityTypeStressGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnArityTypeStressGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-ARITY-TYPE-STRESS-ZERO-HOMOGENEOUS_INT-GLOBAL");

static int32 IndependentCount(const TCHAR* Arity)
{
	if (FCString::Strcmp(Arity, TEXT("ONE")) == 0)
	{
		return 1;
	}
	if (FCString::Strcmp(Arity, TEXT("TWO")) == 0)
	{
		return 2;
	}
	if (FCString::Strcmp(Arity, TEXT("FOUR")) == 0)
	{
		return 4;
	}
	if (FCString::Strcmp(Arity, TEXT("EIGHT")) == 0)
	{
		return 8;
	}
	if (FCString::Strcmp(Arity, TEXT("SIXTEEN")) == 0)
	{
		return 16;
	}
	if (FCString::Strcmp(Arity, TEXT("THIRTY_TWO")) == 0)
	{
		return 32;
	}
	if (FCString::Strcmp(Arity, TEXT("SIXTY_FOUR")) == 0)
	{
		return 64;
	}
	return 0;
}

static bool IndependentIsBool(const TCHAR* Pattern, const int32 Index)
{
	if (FCString::Strcmp(Pattern, TEXT("HOMOGENEOUS_BOOL")) == 0)
	{
		return true;
	}
	if (FCString::Strcmp(Pattern, TEXT("ALTERNATING_INT_BOOL")) == 0)
	{
		return (Index % 2) == 1;
	}
	if (FCString::Strcmp(Pattern, TEXT("ALTERNATING_BOOL_INT")) == 0)
	{
		return (Index % 2) == 0;
	}
	return false;
}

static int32 IndependentExpected(const TCHAR* Arity, const TCHAR* Pattern)
{
	const int32 Count = IndependentCount(Arity);
	if (Count == 0)
	{
		return 42;
	}
	int32 Result = 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Result += IndependentIsBool(Pattern, Index) ? ((Index % 2) == 0 ? 1 : 0) : (Index + 1);
	}
	return Result;
}

static FString IndependentNeedle(const TCHAR* Arity, const TCHAR* Pattern, const TCHAR* Target)
{
	if (FCString::Strcmp(Arity, TEXT("ZERO")) == 0)
	{
		return TEXT("return 42;");
	}
	if (FCString::Strcmp(Pattern, TEXT("HOMOGENEOUS_BOOL")) == 0)
	{
		return TEXT("bool P0");
	}
	if (FCString::Strcmp(Target, TEXT("NAMESPACE_GLOBAL")) == 0)
	{
		return TEXT("namespace N");
	}
	if (FCString::Strcmp(Target, TEXT("INSTANCE_METHOD")) == 0)
	{
		return TEXT("struct FOwner");
	}
	return TEXT("int P0");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kArities[] = {
		TEXT("ZERO"), TEXT("ONE"), TEXT("TWO"), TEXT("FOUR"),
		TEXT("EIGHT"), TEXT("SIXTEEN"), TEXT("THIRTY_TWO"), TEXT("SIXTY_FOUR")};
	static const TCHAR* const kPatterns[] = {
		TEXT("HOMOGENEOUS_INT"), TEXT("HOMOGENEOUS_BOOL"),
		TEXT("ALTERNATING_INT_BOOL"), TEXT("ALTERNATING_BOOL_INT")};
	static const TCHAR* const kTargets[] = {TEXT("GLOBAL"), TEXT("NAMESPACE_GLOBAL"), TEXT("INSTANCE_METHOD")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(96);
	for (int32 Index = 0; Index < 96; ++Index)
	{
		const TCHAR* const Arity = kArities[Index / 12];
		const TCHAR* const Pattern = kPatterns[(Index / 3) % 4];
		const TCHAR* const Target = kTargets[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FN-ARITY-TYPE-STRESS-%s-%s-%s"), Arity, Pattern, Target);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Expected = IndependentExpected(Arity, Pattern);
		Cell.Needle = IndependentNeedle(Arity, Pattern, Target);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnArityTypeStressGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnArityTypeStressGenerator]")
{
	using namespace FnArityTypeStressGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnArityTypeStressArity;
	using AngelscriptTest::Generate::EFnArityTypeStressPattern;
	using AngelscriptTest::Generate::EFnArityTypeStressTarget;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnArityTypeStressGenerator;
	using AngelscriptTest::Generate::FFnArityTypeStressParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnArityTypeStressGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-ARITY-TYPE-STRESS")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnArityTypeStressZeroHomogeneousIntGlobal")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnArityTypeStressGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnArityTypeStressGenerator dump path=%s cases=96 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 96);
	REQUIRE(Cases.Num() == 96);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnArityTypeStressGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
		CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
		CHECK(Aggregate.Contains(Expected.Needle));
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FFnArityTypeStressParams DefaultParams;
	CHECK(Generator.BuildSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Arity = static_cast<EFnArityTypeStressArity>(8);
	CHECK(Generator.BuildSource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-ARITY-TYPE-STRESS-")) == 96);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnArityTypeStressGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnArityTypeStressGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

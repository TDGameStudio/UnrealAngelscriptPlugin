#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnArityTargetGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnArityTargetGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-ARITY-TARGET-ZERO-GLOBAL");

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
	if (FCString::Strcmp(Arity, TEXT("THREE")) == 0)
	{
		return 3;
	}
	if (FCString::Strcmp(Arity, TEXT("EIGHT")) == 0)
	{
		return 8;
	}
	if (FCString::Strcmp(Arity, TEXT("CURRENT_BOUNDARY")) == 0)
	{
		return 64;
	}
	if (FCString::Strcmp(Arity, TEXT("BOUNDARY_PLUS_ONE")) == 0)
	{
		return 65;
	}
	return 0;
}

static int32 IndependentExpected(const TCHAR* Arity)
{
	const int32 Count = IndependentCount(Arity);
	return Count == 0 ? 42 : Count * (Count + 1) / 2;
}

static FString IndependentNeedle(const TCHAR* Arity, const TCHAR* Target)
{
	if (FCString::Strcmp(Arity, TEXT("ZERO")) == 0)
	{
		return TEXT("return 42;");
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
		TEXT("ZERO"), TEXT("ONE"), TEXT("TWO"), TEXT("THREE"),
		TEXT("EIGHT"), TEXT("CURRENT_BOUNDARY"), TEXT("BOUNDARY_PLUS_ONE")};
	static const TCHAR* const kTargets[] = {TEXT("GLOBAL"), TEXT("NAMESPACE_GLOBAL"), TEXT("INSTANCE_METHOD")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(21);
	for (int32 Index = 0; Index < 21; ++Index)
	{
		const TCHAR* const Arity = kArities[Index / 3];
		const TCHAR* const Target = kTargets[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FN-ARITY-TARGET-%s-%s"), Arity, Target);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Expected = IndependentExpected(Arity);
		Cell.Needle = IndependentNeedle(Arity, Target);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnArityTargetGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnArityTargetGenerator]")
{
	using namespace FnArityTargetGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnArityTargetArity;
	using AngelscriptTest::Generate::EFnArityTargetTarget;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnArityTargetGenerator;
	using AngelscriptTest::Generate::FFnArityTargetParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnArityTargetGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-ARITY-TARGET")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnArityTargetZeroGlobal")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnArityTargetGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnArityTargetGenerator dump path=%s cases=21 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 21);
	REQUIRE(Cases.Num() == 21);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnArityTargetGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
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

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangFnArityTargetZeroGlobal()")));

	FFnArityTargetParams DefaultParams;
	CHECK(Generator.BuildAritySource(DefaultParams).Contains(TEXT("int Entry()")));
	CHECK(Generator.BuildAritySource(DefaultParams).Contains(TEXT("return 42;")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildAritySource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildAritySource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Arity = static_cast<EFnArityTargetArity>(7);
	CHECK(Generator.BuildAritySource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == 42);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-ARITY-TARGET-")) == 21);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnArityTargetGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnArityTargetGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

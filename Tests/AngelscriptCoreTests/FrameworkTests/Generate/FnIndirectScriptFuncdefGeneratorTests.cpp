#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnIndirectScriptFuncdefGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnIndirectScriptFuncdefGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-INDIRECT-SCRIPT-FUNCDEF-DECLARATION_METADATA");

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kScenarios[] = {
		TEXT("DECLARATION_METADATA"), TEXT("COMPATIBLE_DIRECT"), TEXT("COMPATIBLE_NESTED"),
		TEXT("NULL_OR_UNBOUND"), TEXT("INCOMPATIBLE_SIGNATURE"), TEXT("REBUILD_OR_REBIND")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(6);
	for (int32 Index = 0; Index < 6; ++Index)
	{
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FN-INDIRECT-SCRIPT-FUNCDEF-%s"), kScenarios[Index]);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = FString::Printf(TEXT("funcdef int FScriptCallback_%s(int Value);"), kScenarios[Index]);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnIndirectScriptFuncdefGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnIndirectScriptFuncdefGenerator]")
{
	using namespace FnIndirectScriptFuncdefGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnIndirectScriptFuncdefScenario;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnIndirectScriptFuncdefGenerator;
	using AngelscriptTest::Generate::FFnIndirectScriptFuncdefParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnIndirectScriptFuncdefGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-INDIRECT-SCRIPT-FUNCDEF")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnIndirectScriptFuncdefDeclarationMetadata")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnIndirectScriptFuncdefGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnIndirectScriptFuncdefGenerator dump path=%s cases=6 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 0);
	CHECK(Aggregate == FString());
	CHECK(RepeatAggregate == Aggregate);
	REQUIRE(Cases.Num() == 6);
	CHECK(RejectIds.Num() == 6);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnIndirectScriptFuncdefGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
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
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FFnIndirectScriptFuncdefParams DefaultParams;
	CHECK(Generator.BuildScriptFuncdefSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildScriptFuncdefSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildScriptFuncdefSource(DefaultParams).IsEmpty());
	DefaultParams.Scenario = static_cast<EFnIndirectScriptFuncdefScenario>(6);
	CHECK(Generator.BuildScriptFuncdefSource(DefaultParams).IsEmpty());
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
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-INDIRECT-SCRIPT-FUNCDEF-")) == 6);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 6);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnIndirectScriptFuncdefGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnIndirectScriptFuncdefGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnMixinFreeCallRejectionGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnMixinFreeCallRejectionGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-MIXIN-FREE-CALL-REJECTION-GLOBAL");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kNamespaces[] = {TEXT("GLOBAL"), TEXT("NESTED")};
	TArray<FExpectedCell> Cells;
	Cells.SetNum(2);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FN-MIXIN-FREE-CALL-REJECTION-%s"), kNamespaces[Index]);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = TEXT("AddToCounter(Value, 3);");
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnMixinFreeCallRejectionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnMixinFreeCallRejectionGenerator]")
{
	using namespace FnMixinFreeCallRejectionGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnMixinFreeCallRejectionNamespace;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnMixinFreeCallRejectionGenerator;
	using AngelscriptTest::Generate::FFnMixinFreeCallRejectionParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnMixinFreeCallRejectionGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-MIXIN-FREE-CALL-REJECTION")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnMixinFreeCallRejectionGlobal")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnMixinFreeCallRejectionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnMixinFreeCallRejectionGenerator dump path=%s cases=2 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 0);
	REQUIRE(Cases.Num() == 2);
	REQUIRE(ExpectedCells.Num() == 2);
	CHECK(RejectIds.Num() == 2);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.IsEmpty());

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnMixinFreeCallRejectionGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		++RejectCount;
		CHECK(Cases[Index].EntryDeclaration == FString());
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
		CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
		CHECK(Cases[Index].ExpectedException.IsEmpty());
		CHECK(Generator.GetExpected(Expected.CaseId) == 0);
		CHECK(RejectIds.Contains(Expected.CaseId));
		const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
		CHECK(RejectSource.Contains(Expected.Needle));
		CHECK(RejectSource.Contains(TEXT("mixin void AddToCounter")));
		CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
		CHECK(Generator.BuildRejectSource(Expected.CaseId) == RejectSource);
		FString GeneratedBody;
		CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}
	CHECK(RejectCount == 2);

	FFnMixinFreeCallRejectionParams DefaultParams;
	CHECK(Generator.BuildFnMixinFreeCallRejectionSource(DefaultParams).IsEmpty());
	FFnMixinFreeCallRejectionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildFnMixinFreeCallRejectionSource(ProbeParams).IsEmpty());
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildFnMixinFreeCallRejectionSource(ProbeParams).IsEmpty());
	FFnMixinFreeCallRejectionParams InvalidEnum = DefaultParams;
	InvalidEnum.Namespace = static_cast<EFnMixinFreeCallRejectionNamespace>(2);
	CHECK(Generator.BuildFnMixinFreeCallRejectionSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.BuildRejectSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK_FALSE(Relisted[0].ExpectedReturn.IsSet());

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/FnMixinFreeCallRejectionGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\FnMixinFreeCallRejectionGenerator.as"))));
	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-MIXIN-FREE-CALL-REJECTION-")) == 2);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 2);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		CHECK(DumpBody.Contains(Expected.Needle));
	}
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnMixinFreeCallRejectionGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnMixinFreeCallRejectionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

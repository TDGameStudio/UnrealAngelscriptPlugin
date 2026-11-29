#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestDeclFailureRecoveryGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace DeclFailureRecoveryGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-DECL-FAILURE-RECOVERY-UNBALANCED_CLASS-ENTRY_BODY-LF");

static FString IndependentNeedle(const TCHAR* Form)
{
	if (FCString::Strcmp(Form, TEXT("UNBALANCED_CLASS")) == 0)
	{
		return TEXT("class FBroken");
	}
	if (FCString::Strcmp(Form, TEXT("BAD_PARAMETER_LIST")) == 0)
	{
		return TEXT("int A,, int B");
	}
	if (FCString::Strcmp(Form, TEXT("UNCLOSED_FUNCTION_BODY")) == 0)
	{
		return TEXT("return 1;");
	}
	if (FCString::Strcmp(Form, TEXT("MISSING_TYPE_NAME")) == 0)
	{
		return TEXT("int;");
	}
	if (FCString::Strcmp(Form, TEXT("UNEXPECTED_HANDLE")) == 0)
	{
		return TEXT("int @Broken;");
	}
	return TEXT("MissingBase");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kForms[] = {
		TEXT("UNBALANCED_CLASS"), TEXT("BAD_PARAMETER_LIST"), TEXT("UNCLOSED_FUNCTION_BODY"),
		TEXT("MISSING_TYPE_NAME"), TEXT("UNEXPECTED_HANDLE"), TEXT("UNKNOWN_BASE")};
	static const TCHAR* const kPlacements[] = {
		TEXT("ENTRY_BODY"), TEXT("AFTER_VALID_FUNCTION"), TEXT("INSIDE_NAMESPACE")};
	TArray<FExpectedCell> Cells;
	Cells.SetNum(18);
	for (int32 Index = 0; Index < 18; ++Index)
	{
		const TCHAR* const Form = kForms[Index / 3];
		const TCHAR* const Placement = kPlacements[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-DECL-FAILURE-RECOVERY-%s-%s-LF"),
			Form,
			Placement);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = IndependentNeedle(Form);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.DeclFailureRecoveryGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][DeclFailureRecoveryGenerator]")
{
	using namespace DeclFailureRecoveryGeneratorTestHelpers;

	using AngelscriptTest::Generate::EDeclFailureRecoveryForm;
	using AngelscriptTest::Generate::EDeclFailureRecoveryLineEnding;
	using AngelscriptTest::Generate::EDeclFailureRecoveryPlacement;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FDeclFailureRecoveryGenerator;
	using AngelscriptTest::Generate::FDeclFailureRecoveryParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FDeclFailureRecoveryGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-DECL-FAILURE-RECOVERY")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangDeclFailureRecoveryUnbalancedClassEntryBodyLf")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("DeclFailureRecoveryGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("DeclFailureRecoveryGenerator dump path=%s cases=18 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 0);
	CHECK(Aggregate == FString());
	CHECK(RepeatAggregate == Aggregate);
	REQUIRE(Cases.Num() == 18);
	CHECK(RejectIds.Num() == 18);

	int32 RejectCount = 0;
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
		++RejectCount;
	}
	CHECK(RejectCount == 18);

	CHECK(Generator.BuildRejectSource(ProbeCaseId) == Generator.BuildRejectSource(ProbeCaseId));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));

	FDeclFailureRecoveryParams DefaultParams;
	const FString DefaultInvalid = Generator.BuildInvalidSource(DefaultParams);
	CHECK(DefaultInvalid.Contains(TEXT("int Entry()")));
	CHECK(DefaultInvalid.Contains(TEXT("class FBroken")));
	FDeclFailureRecoveryParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildInvalidSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildInvalidSource(ProbeParams).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/DeclFailureRecoveryGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Generator.BuildRejectSource(Expected.CaseId);
		CHECK(CaseSource.Contains(Expected.Needle));
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FDeclFailureRecoveryParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildInvalidSource(InvalidName).IsEmpty());
	FDeclFailureRecoveryParams InvalidEnum = DefaultParams;
	InvalidEnum.Form = static_cast<EDeclFailureRecoveryForm>(6);
	CHECK(Generator.BuildInvalidSource(InvalidEnum).IsEmpty());
	FDeclFailureRecoveryParams CrlfParams = DefaultParams;
	CrlfParams.LineEnding = EDeclFailureRecoveryLineEnding::Crlf;
	CHECK(Generator.BuildInvalidSource(CrlfParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-DECL-COLLISION-LEFT_THEN_RIGHT-SAME-FUNCTION_OVERLOAD")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-DECL-FAILURE-RECOVERY-")) == 18);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 18);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/DeclFailureRecoveryGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("DeclFailureRecoveryGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

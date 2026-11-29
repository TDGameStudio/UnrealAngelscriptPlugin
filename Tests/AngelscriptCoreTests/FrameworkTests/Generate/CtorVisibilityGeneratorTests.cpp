#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestCtorVisibilityGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace CtorVisibilityGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CTOR-VISIBILITY-EXACT-OWNER-DEFAULT");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static bool IndependentDirect(const TCHAR* Selection)
{
	return FCString::Strcmp(Selection, TEXT("EXACT")) == 0
		|| FCString::Strcmp(Selection, TEXT("PROMOTION")) == 0
		|| FCString::Strcmp(Selection, TEXT("EXPLICIT_CAST")) == 0;
}

static bool IndependentAccessible(const TCHAR* Visibility, const TCHAR* Site)
{
	if (FCString::Strcmp(Visibility, TEXT("DEFAULT")) == 0)
	{
		return true;
	}
	if (FCString::Strcmp(Visibility, TEXT("PROTECTED")) == 0)
	{
		return FCString::Strcmp(Site, TEXT("OWNER")) == 0 || FCString::Strcmp(Site, TEXT("DERIVED")) == 0;
	}
	return FCString::Strcmp(Site, TEXT("OWNER")) == 0;
}

static bool IndependentReject(const TCHAR* Selection, const TCHAR* Site, const TCHAR* Visibility)
{
	return !IndependentDirect(Selection) || !IndependentAccessible(Visibility, Site);
}

static FString IndependentNeedle(const TCHAR* Selection, const TCHAR* Site, const TCHAR* Visibility)
{
	if (FCString::Strcmp(Selection, TEXT("PROMOTION")) == 0)
	{
		return TEXT("int8(7)");
	}
	if (FCString::Strcmp(Selection, TEXT("EXPLICIT_CAST")) == 0)
	{
		return TEXT("int64(int8(7))");
	}
	if (FCString::Strcmp(Selection, TEXT("IMPLICIT_REJECTED")) == 0)
	{
		return TEXT("ConsumeVisibilityTarget");
	}
	if (FCString::Strcmp(Selection, TEXT("AMBIGUOUS")) == 0)
	{
		return TEXT("float Extra = 1.0f");
	}
	if (FCString::Strcmp(Selection, TEXT("MISSING")) == 0)
	{
		return TEXT("FVisibilityNoMatch");
	}
	if (FCString::Strcmp(Site, TEXT("DERIVED")) == 0)
	{
		return TEXT("FVisibilityDerived");
	}
	if (FCString::Strcmp(Site, TEXT("UNRELATED")) == 0)
	{
		return TEXT("FVisibilityUnrelated");
	}
	if (FCString::Strcmp(Visibility, TEXT("PROTECTED")) == 0)
	{
		return TEXT("protected ");
	}
	if (FCString::Strcmp(Visibility, TEXT("PRIVATE")) == 0)
	{
		return TEXT("private ");
	}
	return TEXT("int(7)");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kSelections[] = {
		TEXT("EXACT"), TEXT("PROMOTION"), TEXT("EXPLICIT_CAST"),
		TEXT("IMPLICIT_REJECTED"), TEXT("AMBIGUOUS"), TEXT("MISSING")};
	static const TCHAR* const kSites[] = {
		TEXT("OWNER"), TEXT("DERIVED"), TEXT("UNRELATED"), TEXT("GLOBAL")};
	static const TCHAR* const kVisibilities[] = {
		TEXT("DEFAULT"), TEXT("PROTECTED"), TEXT("PRIVATE")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(72);
	for (int32 Index = 0; Index < 72; ++Index)
	{
		const TCHAR* const Selection = kSelections[Index / 12];
		const TCHAR* const Site = kSites[(Index / 3) % 4];
		const TCHAR* const Visibility = kVisibilities[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CTOR-VISIBILITY-%s-%s-%s"), Selection, Site, Visibility);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Selection, Site, Visibility);
		Cell.Expected = Cell.bReject ? 0 : 7;
		Cell.Needle = IndependentNeedle(Selection, Site, Visibility);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.CtorVisibilityGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][CtorVisibilityGenerator]")
{
	using namespace CtorVisibilityGeneratorTestHelpers;

	using AngelscriptTest::Generate::ECtorVisibilitySelection;
	using AngelscriptTest::Generate::ECtorVisibilitySite;
	using AngelscriptTest::Generate::ECtorVisibilityVisibility;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FCtorVisibilityGenerator;
	using AngelscriptTest::Generate::FCtorVisibilityParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FCtorVisibilityGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CTOR-VISIBILITY")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangCtorVisibilityExactOwnerDefault")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("CtorVisibilityGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("CtorVisibilityGenerator dump path=%s cases=72 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 21);
	REQUIRE(Cases.Num() == 72);
	CHECK(RejectIds.Num() == 51);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangCtorVisibilityExactOwnerDefault()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangCtorVisibilityAmbiguousOwnerDefault()")));
	CHECK(CountOccurrences(Aggregate, TEXT("void RecordConstructorVisibilitySelection(int Marker)")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/CtorVisibilityGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		if (Expected.bReject)
		{
			++RejectCount;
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
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == 7);
			CHECK(Generator.GetExpected(Expected.CaseId) == 7);
			CHECK(Cases[Index].ExpectedException.IsEmpty());
			CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("constructor-visibility")));
			CHECK_FALSE(Cases[Index].bLimitedObservation);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK((GeneratedBody.Contains(Expected.Needle) || Aggregate.Contains(Expected.Needle)));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 51);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);

	FCtorVisibilityParams DefaultParams;
	CHECK(Generator.BuildConstructorVisibilitySource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildConstructorVisibilitySource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildConstructorVisibilitySource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Selection = ECtorVisibilitySelection::Ambiguous;
	CHECK(Generator.BuildConstructorVisibilitySource(DefaultParams).IsEmpty());
	DefaultParams.Selection = ECtorVisibilitySelection::Exact;
	DefaultParams.Site = static_cast<ECtorVisibilitySite>(4);
	CHECK(Generator.BuildConstructorVisibilitySource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CTOR-VISIBILITY-")) == 72);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 51);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/CtorVisibilityGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("CtorVisibilityGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

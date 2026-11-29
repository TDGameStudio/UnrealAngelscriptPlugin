#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestDeclFamilyScopeOrderGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace DeclFamilyScopeOrderGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-DECL-FAMILY-SCOPE-ORDER-FUNCTION-GLOBAL-BEFORE_USE");

static FString IndependentNeedle(const TCHAR* Family)
{
	if (FCString::Strcmp(Family, TEXT("FUNCTION")) == 0)
	{
		return TEXT("FamilyPublishedFunction");
	}
	if (FCString::Strcmp(Family, TEXT("METHOD")) == 0)
	{
		return TEXT("FFamilyMethod");
	}
	if (FCString::Strcmp(Family, TEXT("CLASS")) == 0)
	{
		return TEXT("FFamilyClass");
	}
	if (FCString::Strcmp(Family, TEXT("STRUCT")) == 0)
	{
		return TEXT("FFamilyStruct");
	}
	if (FCString::Strcmp(Family, TEXT("FIELD")) == 0)
	{
		return TEXT("FFamilyField");
	}
	if (FCString::Strcmp(Family, TEXT("CONSTRUCTOR")) == 0)
	{
		return TEXT("FFamilyConstructor");
	}
	if (FCString::Strcmp(Family, TEXT("DESTRUCTOR")) == 0)
	{
		return TEXT("~FFamilyDestructor");
	}
	if (FCString::Strcmp(Family, TEXT("NAMESPACE")) == 0)
	{
		return TEXT("FamilyNamespace");
	}
	if (FCString::Strcmp(Family, TEXT("ENUM")) == 0)
	{
		return TEXT("EFamilyPublished");
	}
	return TEXT("typedef int FamilyPublishedAlias");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kFamilies[] = {
		TEXT("FUNCTION"), TEXT("METHOD"), TEXT("CLASS"), TEXT("STRUCT"), TEXT("FIELD"),
		TEXT("CONSTRUCTOR"), TEXT("DESTRUCTOR"), TEXT("NAMESPACE"), TEXT("ENUM"), TEXT("TYPEDEF")};
	static const TCHAR* const kScopes[] = {
		TEXT("GLOBAL"), TEXT("NAMESPACE"), TEXT("NESTED_NAMESPACE"), TEXT("MEMBER"), TEXT("MULTIPLE_SECTIONS")};
	static const TCHAR* const kOrderings[] = {
		TEXT("BEFORE_USE"), TEXT("FORWARD_USE"), TEXT("SAME_SECTION"), TEXT("LATER_SECTION"),
		TEXT("REVERSED_SECTIONS"), TEXT("REBUILD")};
	TArray<FExpectedCell> Cells;
	Cells.SetNum(300);
	for (int32 Index = 0; Index < 300; ++Index)
	{
		const int32 FamilyIndex = Index / 30;
		const int32 ScopeIndex = (Index / 6) % 5;
		const int32 OrderingIndex = Index % 6;
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-DECL-FAMILY-SCOPE-ORDER-%s-%s-%s"),
			kFamilies[FamilyIndex],
			kScopes[ScopeIndex],
			kOrderings[OrderingIndex]);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Expected = (100 + FamilyIndex) + (200 + ScopeIndex) + (300 + OrderingIndex);
		Cell.Needle = IndependentNeedle(kFamilies[FamilyIndex]);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.DeclFamilyScopeOrderGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][DeclFamilyScopeOrderGenerator]")
{
	using namespace DeclFamilyScopeOrderGeneratorTestHelpers;

	using AngelscriptTest::Generate::EDeclFamilyScopeOrderFamily;
	using AngelscriptTest::Generate::EDeclFamilyScopeOrderOrdering;
	using AngelscriptTest::Generate::EDeclFamilyScopeOrderScope;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FDeclFamilyScopeOrderGenerator;
	using AngelscriptTest::Generate::FDeclFamilyScopeOrderParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FDeclFamilyScopeOrderGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-DECL-FAMILY-SCOPE-ORDER")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangDeclFamilyScopeOrderFunctionGlobalBeforeUse")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("DeclFamilyScopeOrderGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("DeclFamilyScopeOrderGenerator dump path=%s cases=300 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 300);
	REQUIRE(Cases.Num() == 300);

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
		CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
	}
	CHECK(RejectCount == 0);
	CHECK(Generator.GetExpected(ProbeCaseId) == 600);

	CHECK(Generator.BuildCaseSource(ProbeCaseId) == Generator.BuildCaseSource(ProbeCaseId));
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangDeclFamilyScopeOrderFunctionGlobalBeforeUse()")));
	CHECK(CountOccurrences(Aggregate, TEXT("int FamilyWitness")) == 300);
	CHECK(Aggregate.Contains(TEXT("typedef int FamilyPublishedAlias")));
	CHECK_FALSE(Aggregate.Contains(TEXT("BeginNativeScriptLifecycle")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FDeclFamilyScopeOrderParams DefaultParams;
	CHECK(Generator.BuildDeclarationSource(DefaultParams).Contains(TEXT("int Entry()")));
	FDeclFamilyScopeOrderParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildDeclarationSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildDeclarationSource(ProbeParams).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/DeclFamilyScopeOrderGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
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

	FDeclFamilyScopeOrderParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildDeclarationSource(InvalidName).IsEmpty());
	FDeclFamilyScopeOrderParams InvalidEnum = DefaultParams;
	InvalidEnum.Family = static_cast<EDeclFamilyScopeOrderFamily>(15);
	CHECK(Generator.BuildDeclarationSource(InvalidEnum).IsEmpty());
	FDeclFamilyScopeOrderParams FilteredParams = DefaultParams;
	FilteredParams.Family = EDeclFamilyScopeOrderFamily::Funcdef;
	CHECK(Generator.BuildDeclarationSource(FilteredParams).IsEmpty());
	FilteredParams.Family = EDeclFamilyScopeOrderFamily::Function;
	FilteredParams.Scope = EDeclFamilyScopeOrderScope::ImportedModule;
	CHECK(Generator.BuildDeclarationSource(FilteredParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-INH-ACCESS-DEFAULT-FIELD-OWNER")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == 600);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-DECL-FAMILY-SCOPE-ORDER-")) == 300);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 0);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/DeclFamilyScopeOrderGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("DeclFamilyScopeOrderGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

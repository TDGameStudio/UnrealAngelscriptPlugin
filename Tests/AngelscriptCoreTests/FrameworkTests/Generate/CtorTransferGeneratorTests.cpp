#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestCtorTransferGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace CtorTransferGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bLimited = false;
};

static constexpr const TCHAR* ProbeCaseId =
	TEXT("LANG-CTOR-TRANSFER-SCRIPT_VALUE_LOCAL-COPY_DECLARATION_LOCAL-INITIAL_IDENTITY_VALUE");
static constexpr const TCHAR* ZeroCaseId =
	TEXT("LANG-CTOR-TRANSFER-SCRIPT_VALUE_LOCAL-COPY_DECLARATION_LOCAL-TARGET_MUTATION_RELATION");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static bool IndependentComposite(const TCHAR* Source)
{
	return FCString::Strcmp(Source, TEXT("SCRIPT_VALUE_LOCAL")) == 0
		|| FCString::Strcmp(Source, TEXT("SCRIPT_VALUE_TEMPORARY")) == 0
		|| FCString::Strcmp(Source, TEXT("SCRIPT_VALUE_RETURN")) == 0
		|| FCString::Strcmp(Source, TEXT("SCRIPT_REFERENCE_LOCAL")) == 0
		|| FCString::Strcmp(Source, TEXT("SCRIPT_REFERENCE_TEMPORARY")) == 0
		|| FCString::Strcmp(Source, TEXT("SCRIPT_REFERENCE_RETURN")) == 0
		|| FCString::Strcmp(Source, TEXT("DERIVED_REFERENCE_EXACT")) == 0
		|| FCString::Strcmp(Source, TEXT("DERIVED_REFERENCE_BASE_VIEW")) == 0;
}

static bool IndependentReference(const TCHAR* Source)
{
	return FCString::Strstr(Source, TEXT("REFERENCE")) != nullptr;
}

static bool IndependentTemporary(const TCHAR* Source)
{
	return FCString::Strstr(Source, TEXT("TEMPORARY")) != nullptr;
}

static int32 IndependentStateValue(const TCHAR* Source, const int32 Value)
{
	return IndependentComposite(Source) ? Value * 10000 + (Value + 100) : Value;
}

static int32 IndependentExpected(const TCHAR* Source, const TCHAR* Observation)
{
	if (FCString::Strcmp(Observation, TEXT("INITIAL_IDENTITY_VALUE")) == 0)
	{
		return IndependentStateValue(Source, 7);
	}
	if (FCString::Strcmp(Observation, TEXT("SOURCE_OR_TEMPORARY_STATE")) == 0)
	{
		return IndependentTemporary(Source) ? -1 : IndependentStateValue(Source, 23);
	}
	if (FCString::Strcmp(Observation, TEXT("TARGET_MUTATION_RELATION")) == 0)
	{
		if (IndependentTemporary(Source))
		{
			return 2;
		}
		return IndependentReference(Source) ? 1 : 0;
	}
	return 1;
}

static FString IndependentNeedle(const TCHAR* Source, const TCHAR* Workflow)
{
	if (FCString::Strcmp(Workflow, TEXT("COPY_DECLARATION_LOCAL")) == 0)
	{
		return TEXT("Copied = Target;");
	}
	if (FCString::Strcmp(Workflow, TEXT("FIELD_CONSTRUCTOR_TRANSFER")) == 0)
	{
		return TEXT("Field = Target;");
	}
	if (FCString::Strcmp(Workflow, TEXT("ASSIGNMENT_LOCAL")) == 0)
	{
		return TEXT("Assigned = Target;");
	}
	if (FCString::Strcmp(Workflow, TEXT("FIELD_ASSIGNMENT_AFTER_DEFAULT")) == 0)
	{
		return TEXT("Field = Target;");
	}
	if (FCString::Strcmp(Workflow, TEXT("ARGUMENT_TRANSFER")) == 0)
	{
		return TEXT("int Auxiliary = Target.Value;");
	}
	if (FCString::Strcmp(Workflow, TEXT("SELF_ASSIGNMENT")) == 0)
	{
		return TEXT("Target = Target;");
	}
	if (FCString::Strcmp(Workflow, TEXT("CHAINED_ASSIGNMENT")) == 0)
	{
		return TEXT("Last = Mid = Target;");
	}
	if (FCString::Strcmp(Source, TEXT("NATIVE_VALUE_LOCAL")) == 0
		|| FCString::Strcmp(Source, TEXT("NATIVE_VALUE_TEMPORARY")) == 0
		|| FCString::Strcmp(Source, TEXT("NATIVE_VALUE_RETURN")) == 0)
	{
		return TEXT("FNativeCaseValue");
	}
	if (IndependentReference(Source) && FCString::Strstr(Source, TEXT("NATIVE")) != nullptr)
	{
		return TEXT("FNativeCaseReference");
	}
	if (FCString::Strstr(Source, TEXT("DERIVED")) != nullptr)
	{
		return TEXT("FTransferDerived");
	}
	if (IndependentReference(Source))
	{
		return TEXT("FTransferReference");
	}
	return TEXT("FTransferValue");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kSources[] = {
		TEXT("SCRIPT_VALUE_LOCAL"), TEXT("SCRIPT_VALUE_TEMPORARY"), TEXT("SCRIPT_VALUE_RETURN"),
		TEXT("NATIVE_VALUE_LOCAL"), TEXT("NATIVE_VALUE_TEMPORARY"), TEXT("NATIVE_VALUE_RETURN"),
		TEXT("SCRIPT_REFERENCE_LOCAL"), TEXT("SCRIPT_REFERENCE_TEMPORARY"), TEXT("SCRIPT_REFERENCE_RETURN"),
		TEXT("NATIVE_REFERENCE_LOCAL"), TEXT("NATIVE_REFERENCE_TEMPORARY"), TEXT("NATIVE_REFERENCE_RETURN"),
		TEXT("DERIVED_REFERENCE_EXACT"), TEXT("DERIVED_REFERENCE_BASE_VIEW")};
	static const TCHAR* const kWorkflows[] = {
		TEXT("COPY_DECLARATION_LOCAL"), TEXT("FIELD_CONSTRUCTOR_TRANSFER"), TEXT("ASSIGNMENT_LOCAL"),
		TEXT("FIELD_ASSIGNMENT_AFTER_DEFAULT"), TEXT("ARGUMENT_TRANSFER"), TEXT("RETURN_TRANSFER"),
		TEXT("SELF_ASSIGNMENT"), TEXT("CHAINED_ASSIGNMENT")};
	static const TCHAR* const kObservations[] = {
		TEXT("INITIAL_IDENTITY_VALUE"), TEXT("SOURCE_OR_TEMPORARY_STATE"),
		TEXT("TARGET_MUTATION_RELATION"), TEXT("LIFECYCLE_CLEANUP")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(448);
	for (int32 Index = 0; Index < 448; ++Index)
	{
		const TCHAR* const Source = kSources[Index / 32];
		const TCHAR* const Workflow = kWorkflows[(Index / 4) % 8];
		const TCHAR* const Observation = kObservations[Index % 4];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CTOR-TRANSFER-%s-%s-%s"), Source, Workflow, Observation);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bLimited = FCString::Strcmp(Observation, TEXT("LIFECYCLE_CLEANUP")) == 0;
		Cell.Expected = IndependentExpected(Source, Observation);
		Cell.Needle = IndependentNeedle(Source, Workflow);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.CtorTransferGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][CtorTransferGenerator]")
{
	using namespace CtorTransferGeneratorTestHelpers;

	using AngelscriptTest::Generate::ECtorTransferObservation;
	using AngelscriptTest::Generate::ECtorTransferSource;
	using AngelscriptTest::Generate::ECtorTransferWorkflow;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FCtorTransferGenerator;
	using AngelscriptTest::Generate::FCtorTransferParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FCtorTransferGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CTOR-TRANSFER")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangCtorTransferScriptValueLocalCopyDeclarationLocalInitialIdentityValue")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("CtorTransferGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("CtorTransferGenerator dump path=%s cases=448 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 448);
	REQUIRE(Cases.Num() == 448);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(
		TEXT("int EntryLangCtorTransferScriptValueLocalCopyDeclarationLocalInitialIdentityValue()")));
	CHECK(CountOccurrences(Aggregate, TEXT("struct FTransferValue")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/CtorTransferGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 ZeroCount = 0;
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
		CHECK(Cases[Index].ExpectedException.IsEmpty());
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("constructor-transfer")));
		CHECK(Cases[Index].bLimitedObservation == Expected.bLimited);
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		if (Expected.Expected == 0)
		{
			++ZeroCount;
		}
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}
	CHECK(ZeroCount > 0);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);

	FCtorTransferParams DefaultParams;
	CHECK(Generator.BuildConstructorTransferSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildConstructorTransferSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildConstructorTransferSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Source = static_cast<ECtorTransferSource>(14);
	CHECK(Generator.BuildConstructorTransferSource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);
	CHECK(Generator.GetExpected(ZeroCaseId) == 0);
	bool bFoundZeroCase = false;
	for (const FGeneratedCaseInfo& Info : Cases)
	{
		if (Info.CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Info.ExpectedReturn.IsSet());
			CHECK(Info.ExpectedReturn.Get(MIN_int32) == 0);
		}
	}
	CHECK(bFoundZeroCase);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CTOR-TRANSFER-")) == 448);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 0);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/CtorTransferGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("CtorTransferGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

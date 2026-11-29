#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestForeachSizeVariableGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ForeachSizeVariableGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	int32 Expected = 0;
	bool bReject = false;
	bool bFault = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FE-SIZE-VARIABLE-EMPTY-PRIMITIVE-VALUE-COMPLETE");
static constexpr const TCHAR* ZeroCaseId = TEXT("LANG-FE-SIZE-VARIABLE-EMPTY-PRIMITIVE-VALUE-COMPLETE");

static int32 IndependentCount(const TCHAR* Size)
{
	if (FCString::Strcmp(Size, TEXT("EMPTY")) == 0)
	{
		return 0;
	}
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

static bool IndependentReject(const TCHAR* Element, const TCHAR* Variable)
{
	return FCString::Strcmp(Variable, TEXT("INCOMPATIBLE")) == 0
		|| FCString::Strcmp(Element, TEXT("REFERENCE_OBJECT")) == 0
		|| (FCString::Strcmp(Element, TEXT("CONST_ELEMENT")) == 0
			&& FCString::Strcmp(Variable, TEXT("MUTABLE_REFERENCE")) == 0);
}

static int32 IndependentExpected(const TCHAR* Size, const TCHAR* Variable, const TCHAR* Transfer)
{
	const int32 Count = IndependentCount(Size);
	const int32 Contribution = FCString::Strcmp(Variable, TEXT("MUTABLE_REFERENCE")) == 0 ? 2 : 1;
	if (Count == 0)
	{
		return 0;
	}
	if (FCString::Strcmp(Transfer, TEXT("EXCEPTION")) == 0)
	{
		return 0;
	}
	if (FCString::Strcmp(Transfer, TEXT("RETURN")) == 0)
	{
		return Contribution;
	}
	if (FCString::Strcmp(Transfer, TEXT("BREAK_FIRST")) == 0)
	{
		return 0;
	}
	if (FCString::Strcmp(Transfer, TEXT("BREAK_MIDDLE")) == 0)
	{
		return Contribution;
	}
	if (FCString::Strcmp(Transfer, TEXT("BREAK_LAST")) == 0
		|| FCString::Strcmp(Transfer, TEXT("CONTINUE_FIRST")) == 0)
	{
		return (Count - 1) * Contribution;
	}
	if (FCString::Strcmp(Transfer, TEXT("CONTINUE_MIDDLE")) == 0)
	{
		return (Count == 1 ? 1 : Count - 1) * Contribution;
	}
	return Count * Contribution;
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kSizes[] = {TEXT("EMPTY"), TEXT("ONE"), TEXT("TWO"), TEXT("MANY")};
	static const TCHAR* const kElements[] = {
		TEXT("PRIMITIVE"), TEXT("VALUE_OBJECT"), TEXT("REFERENCE_OBJECT"), TEXT("CONST_ELEMENT")};
	static const TCHAR* const kVariables[] = {
		TEXT("VALUE"), TEXT("AUTO"), TEXT("MUTABLE_REFERENCE"), TEXT("CONST_REFERENCE"), TEXT("INCOMPATIBLE")};
	static const TCHAR* const kTransfers[] = {
		TEXT("COMPLETE"), TEXT("BREAK_FIRST"), TEXT("BREAK_MIDDLE"), TEXT("BREAK_LAST"),
		TEXT("CONTINUE_FIRST"), TEXT("CONTINUE_MIDDLE"), TEXT("RETURN"), TEXT("EXCEPTION")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(640);
	for (int32 Index = 0; Index < 640; ++Index)
	{
		const TCHAR* const Size = kSizes[Index / 160];
		const TCHAR* const Element = kElements[(Index / 40) % 4];
		const TCHAR* const Variable = kVariables[(Index / 8) % 5];
		const TCHAR* const Transfer = kTransfers[Index % 8];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-FE-SIZE-VARIABLE-%s-%s-%s-%s"), Size, Element, Variable, Transfer);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Element, Variable);
		Cell.bFault = !Cell.bReject
			&& FCString::Strcmp(Transfer, TEXT("EXCEPTION")) == 0
			&& IndependentCount(Size) > 0;
		Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Size, Variable, Transfer);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ForeachSizeVariableGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ForeachSizeVariableGenerator]")
{
	using namespace ForeachSizeVariableGeneratorTestHelpers;

	using AngelscriptTest::Generate::EForeachElement;
	using AngelscriptTest::Generate::EForeachVariable;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FForeachSizeVariableGenerator;
	using AngelscriptTest::Generate::FForeachSizeVariableParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FForeachSizeVariableGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FE-SIZE-VARIABLE")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFeSizeVariableEmptyPrimitiveValueComplete")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ForeachSizeVariableGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ForeachSizeVariableGenerator dump path=%s cases=640 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 352);
	REQUIRE(Cases.Num() == 640);
	CHECK(RejectIds.Num() == 288);

	int32 RejectCount = 0;
	int32 FaultCount = 0;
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
			CHECK(RejectIds.Contains(Expected.CaseId));
		}
		else if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK(Cases[Index].ExpectedException == FString(TEXT("Divide by zero")));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
		}
	}
	CHECK(RejectCount == 288);
	CHECK(FaultCount == 33);

	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangFeSizeVariableEmptyPrimitiveValueComplete()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangFeSizeVariableEmptyPrimitiveIncompatible")));

	FForeachSizeVariableParams DefaultParams;
	CHECK(Generator.BuildForeachIterationSource(DefaultParams).Contains(TEXT("int Entry()")));
	FForeachSizeVariableParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildForeachIterationSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ForeachSizeVariableGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(TEXT("foreach (")));
		if (Expected.bFault)
		{
			CHECK(GeneratedBody.Contains(TEXT("1 / Zero")));
		}
		CHECK(CountOccurrences(Dump, FString::Printf(TEXT("// Case: %s\n"), *Expected.CaseId)) == 1);
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FForeachSizeVariableParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildForeachIterationSource(InvalidName).IsEmpty());
	FForeachSizeVariableParams InvalidEnum = DefaultParams;
	InvalidEnum.Element = static_cast<EForeachElement>(4);
	CHECK(Generator.BuildForeachIterationSource(InvalidEnum).IsEmpty());
	FForeachSizeVariableParams RejectParams = DefaultParams;
	RejectParams.Variable = EForeachVariable::Incompatible;
	CHECK(Generator.BuildForeachIterationSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-FE-PROTOCOL-COMPLETE-EXACT-SINGLE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);
	CHECK(Generator.GetExpected(ZeroCaseId) == 0);
	bool bFoundZero = false;
	for (const FGeneratedCaseInfo& Info : Cases)
	{
		if (Info.CaseId == ZeroCaseId)
		{
			bFoundZero = true;
			CHECK(Info.ExpectedReturn.IsSet());
			CHECK(Info.ExpectedReturn.Get(MIN_int32) == 0);
		}
	}
	CHECK(bFoundZero);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: ")) == 640);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module\n")) == 288);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ForeachSizeVariableGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ForeachSizeVariableGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

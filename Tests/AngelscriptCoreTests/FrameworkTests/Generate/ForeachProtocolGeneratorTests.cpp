#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestForeachProtocolGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ForeachProtocolGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
	bool bFault = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FE-PROTOCOL-COMPLETE-EXACT-SINGLE");

static bool IndependentComplete(const TCHAR* Protocol)
{
	return FCString::Strcmp(Protocol, TEXT("COMPLETE")) == 0
		|| FCString::Strcmp(Protocol, TEXT("OVERLOADED")) == 0
		|| FCString::Strcmp(Protocol, TEXT("THROWING")) == 0;
}

static bool IndependentResolved(const TCHAR* Resolution)
{
	return FCString::Strcmp(Resolution, TEXT("MISSING")) != 0;
}

static int32 IndependentContribution(const TCHAR* Resolution)
{
	if (FCString::Strcmp(Resolution, TEXT("CONVERSION")) == 0)
	{
		return 2;
	}
	if (FCString::Strcmp(Resolution, TEXT("CONST_OVERLOAD")) == 0)
	{
		return 3;
	}
	if (FCString::Strcmp(Resolution, TEXT("AMBIGUOUS")) == 0)
	{
		return 20;
	}
	return 1;
}

static int32 IndependentExpected(const TCHAR* Protocol, const TCHAR* Resolution, const TCHAR* Nesting)
{
	if (!IndependentComplete(Protocol) || !IndependentResolved(Resolution))
	{
		return 0;
	}
	if (FCString::Strcmp(Protocol, TEXT("THROWING")) == 0
		&& FCString::Strcmp(Resolution, TEXT("AMBIGUOUS")) != 0)
	{
		return 0;
	}
	const int32 Contribution = IndependentContribution(Resolution);
	if (FCString::Strcmp(Nesting, TEXT("SINGLE")) == 0)
	{
		return 2 * Contribution;
	}
	if (FCString::Strcmp(Nesting, TEXT("INSIDE_FOR")) == 0)
	{
		return 4 * Contribution;
	}
	return 6 * Contribution;
}

static FString IndependentNeedle(const TCHAR* Nesting)
{
	if (FCString::Strcmp(Nesting, TEXT("INSIDE_FOR")) == 0)
	{
		return TEXT("for (int OuterIndex = 0; OuterIndex < 2; ++OuterIndex)");
	}
	if (FCString::Strcmp(Nesting, TEXT("CONTAINS_FOR")) == 0)
	{
		return TEXT("for (int Index = 0; Index < 2; ++Index)");
	}
	if (FCString::Strcmp(Nesting, TEXT("DISTINCT_ITERABLE")) == 0)
	{
		return TEXT("OtherRange");
	}
	if (FCString::Strcmp(Nesting, TEXT("SAME_ITERABLE")) == 0)
	{
		return TEXT("OuterValue");
	}
	return TEXT("foreach (");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kProtocols[] = {
		TEXT("COMPLETE"), TEXT("OVERLOADED"), TEXT("MISSING_BEGIN"), TEXT("MISSING_NEXT"),
		TEXT("MISSING_VALUE"), TEXT("MISSING_END"), TEXT("WRONG_PARAMETER"), TEXT("WRONG_RETURN"),
		TEXT("INACCESSIBLE"), TEXT("THROWING")};
	static const TCHAR* const kResolutions[] = {
		TEXT("EXACT"), TEXT("CONVERSION"), TEXT("CONST_OVERLOAD"), TEXT("AMBIGUOUS"), TEXT("MISSING")};
	static const TCHAR* const kNestings[] = {
		TEXT("SINGLE"), TEXT("SAME_ITERABLE"), TEXT("DISTINCT_ITERABLE"), TEXT("INSIDE_FOR"),
		TEXT("CONTAINS_FOR")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(250);
	for (int32 Index = 0; Index < 250; ++Index)
	{
		const TCHAR* const Protocol = kProtocols[Index / 25];
		const TCHAR* const Resolution = kResolutions[(Index / 5) % 5];
		const TCHAR* const Nesting = kNestings[Index % 5];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FE-PROTOCOL-%s-%s-%s"), Protocol, Resolution, Nesting);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = IndependentNeedle(Nesting);
		Cell.bReject = !IndependentComplete(Protocol) || !IndependentResolved(Resolution);
		Cell.bFault = !Cell.bReject
			&& FCString::Strcmp(Protocol, TEXT("THROWING")) == 0
			&& FCString::Strcmp(Resolution, TEXT("AMBIGUOUS")) != 0;
		Cell.Expected = IndependentExpected(Protocol, Resolution, Nesting);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ForeachProtocolGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ForeachProtocolGenerator]")
{
	using namespace ForeachProtocolGeneratorTestHelpers;

	using AngelscriptTest::Generate::EForeachProtocol;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FForeachProtocolGenerator;
	using AngelscriptTest::Generate::FForeachProtocolParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FForeachProtocolGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FE-PROTOCOL")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFeProtocolCompleteExactSingle")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ForeachProtocolGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ForeachProtocolGenerator dump path=%s cases=250 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 60);
	REQUIRE(Cases.Num() == 250);
	CHECK(RejectIds.Num() == 190);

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
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == Generator.BuildRejectSource(Expected.CaseId));
		}
		else if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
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
	CHECK(RejectCount == 190);
	CHECK(FaultCount == 15);

	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangFeProtocolCompleteExactSingle()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangFeProtocolMissingBegin")));

	FForeachProtocolParams DefaultParams;
	CHECK(Generator.BuildForeachProtocolSource(DefaultParams).Contains(TEXT("int Entry()")));
	FForeachProtocolParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildForeachProtocolSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ForeachProtocolGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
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

	FForeachProtocolParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildForeachProtocolSource(InvalidName).IsEmpty());
	FForeachProtocolParams InvalidEnum = DefaultParams;
	InvalidEnum.Protocol = static_cast<EForeachProtocol>(10);
	CHECK(Generator.BuildForeachProtocolSource(InvalidEnum).IsEmpty());
	FForeachProtocolParams RejectParams = DefaultParams;
	RejectParams.Protocol = EForeachProtocol::MissingBegin;
	CHECK(Generator.BuildForeachProtocolSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-DTOR-PARTIAL-INDEPENDENT-BEFORE_ROOT-NORMAL")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: ")) == 250);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module\n")) == 190);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ForeachProtocolGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ForeachProtocolGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

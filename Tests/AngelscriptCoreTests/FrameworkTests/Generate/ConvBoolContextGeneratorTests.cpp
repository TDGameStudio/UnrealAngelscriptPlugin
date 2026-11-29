#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestConvBoolContextGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ConvBoolContextGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CONV-BOOL-CONTEXT-BOOL-IF-ZERO");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CONV-ABI-FLOAT-FLOAT32-ARGUMENT");

static bool IndependentReject(const TCHAR* Source)
{
	return FCString::Strcmp(Source, TEXT("BOOL")) != 0;
}

static int32 IndependentExpected(const TCHAR* Value)
{
	return FCString::Strcmp(Value, TEXT("ZERO")) == 0 ? 0 : 1;
}

static FString IndependentNeedle(const TCHAR* Context)
{
	if (FCString::Strcmp(Context, TEXT("IF")) == 0)
	{
		return TEXT("if (SourceValue)");
	}
	if (FCString::Strcmp(Context, TEXT("WHILE")) == 0)
	{
		return TEXT("while (SourceValue)");
	}
	if (FCString::Strcmp(Context, TEXT("TERNARY_CONDITION")) == 0)
	{
		return TEXT("return SourceValue ? 1 : 0;");
	}
	if (FCString::Strcmp(Context, TEXT("LOGICAL_AND")) == 0)
	{
		return TEXT("return SourceValue && true ? 1 : 0;");
	}
	if (FCString::Strcmp(Context, TEXT("LOGICAL_OR")) == 0)
	{
		return TEXT("return SourceValue || false ? 1 : 0;");
	}
	return TEXT("return SourceValue ^^ false ? 1 : 0;");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kSources[] = {
		TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"), TEXT("UINT8"), TEXT("UINT16"),
		TEXT("UINT"), TEXT("UINT64"), TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("BOOL"), TEXT("ENUM"),
		TEXT("TYPEDEF")};
	static const TCHAR* const kContexts[] = {
		TEXT("IF"), TEXT("WHILE"), TEXT("TERNARY_CONDITION"), TEXT("LOGICAL_AND"), TEXT("LOGICAL_OR"),
		TEXT("LOGICAL_XOR")};
	static const TCHAR* const kValues[] = {TEXT("ZERO"), TEXT("ONE"), TEXT("NEGATIVE")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(234);
	for (int32 Index = 0; Index < 234; ++Index)
	{
		const TCHAR* const Source = kSources[Index / 18];
		const TCHAR* const Context = kContexts[(Index / 3) % 6];
		const TCHAR* const Value = kValues[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CONV-BOOL-CONTEXT-%s-%s-%s"), Source, Context, Value);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Source);
		Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Value);
		Cell.Needle = IndependentNeedle(Context);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ConvBoolContextGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ConvBoolContextGenerator]")
{
	using namespace ConvBoolContextGeneratorTestHelpers;

	using AngelscriptTest::Generate::EConvBoolContextContext;
	using AngelscriptTest::Generate::EConvBoolContextSource;
	using AngelscriptTest::Generate::EConvBoolContextValue;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FConvBoolContextGenerator;
	using AngelscriptTest::Generate::FConvBoolContextParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FConvBoolContextGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CONV-BOOL-CONTEXT")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangConvBoolContextBoolIfZero")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ConvBoolContextGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ConvBoolContextGenerator dump path=%s cases=234 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 18);
	REQUIRE(Cases.Num() == 234);
	CHECK(RejectIds.Num() == 216);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ConvBoolContextGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	bool bFoundZeroCase = false;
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
			if (Representative.Contains(Expected.EntryName))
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
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			CHECK(GeneratedBody.Contains(TEXT("bool SourceValue =")));
			if (Expected.CaseId == ProbeCaseId)
			{
				bFoundZeroCase = true;
				CHECK(Expected.Expected == 0);
			}
			if (Representative.Contains(Expected.EntryName))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 216);
	CHECK(bFoundZeroCase);
	CHECK(Generator.GetExpected(ProbeCaseId) == 0);

	FConvBoolContextParams DefaultParams;
	CHECK(Generator.BuildBoolConversionSource(DefaultParams).IsEmpty());
	FConvBoolContextParams BoolParams;
	BoolParams.Source = EConvBoolContextSource::Bool;
	CHECK(Generator.BuildBoolConversionSource(BoolParams).Contains(TEXT("int Entry()")));
	BoolParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildBoolConversionSource(BoolParams).Contains(TEXT("int ProbeEntry()")));
	BoolParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildBoolConversionSource(BoolParams).IsEmpty());
	BoolParams.FunctionName.Reset();
	BoolParams.Context = static_cast<EConvBoolContextContext>(6);
	CHECK(Generator.BuildBoolConversionSource(BoolParams).IsEmpty());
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
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CONV-BOOL-CONTEXT-")) == 234);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 216);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ConvBoolContextGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ConvBoolContextGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

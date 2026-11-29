#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestConvFloatFiniteSpecialGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ConvFloatFiniteSpecialGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString ValueNeedle;
	FString FormNeedle;
	FString ReturnNeedle;
	int32 Expected = 0;
	bool bLimited = false;
	bool bHost = false;
};

static constexpr const TCHAR* ProbeCaseId =
	TEXT("LANG-CONV-FLOAT-FINITE-SPECIAL-FLOAT32-INT8-ASSIGNMENT-POSITIVE_ZERO");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CONV-ABI-FLOAT-FLOAT32-ARGUMENT");

static uint64 IndependentBits(const TCHAR* Source, const TCHAR* Target, const TCHAR* Value)
{
	if (FCString::Strcmp(Value, TEXT("POSITIVE_ZERO")) == 0)
	{
		return 0;
	}
	if (FCString::Strcmp(Value, TEXT("NEGATIVE_ZERO")) == 0)
	{
		if (FCString::Strcmp(Target, TEXT("FLOAT32")) == 0)
		{
			return 0x80000000ull;
		}
		if (FCString::Strcmp(Target, TEXT("FLOAT64")) == 0)
		{
			return 0x8000000000000000ull;
		}
		return 0;
	}
	if (FCString::Strcmp(Target, TEXT("FLOAT32")) == 0)
	{
		return FCString::Strcmp(Source, TEXT("FLOAT32")) == 0 ? 1ull : 0ull;
	}
	if (FCString::Strcmp(Target, TEXT("FLOAT64")) == 0)
	{
		return FCString::Strcmp(Source, TEXT("FLOAT32")) == 0 ? 0x36A0000000000000ull : 1ull;
	}
	return 0;
}

static bool IndependentLimited(const TCHAR* Target, const uint64 Bits)
{
	return FCString::Strcmp(Target, TEXT("FLOAT64")) == 0 && Bits > static_cast<uint64>(MAX_int32);
}

static int32 IndependentExpected(const TCHAR* Target, const uint64 Bits, const bool bLimited)
{
	if (bLimited)
	{
		return 0;
	}
	if (FCString::Strcmp(Target, TEXT("FLOAT32")) == 0)
	{
		return static_cast<int32>(static_cast<uint32>(Bits));
	}
	return static_cast<int32>(Bits);
}

static FString IndependentValueNeedle(const TCHAR* Source, const TCHAR* Value)
{
	const TCHAR* const Type = FCString::Strcmp(Source, TEXT("FLOAT64")) == 0 ? TEXT("float") : TEXT("float32");
	if (FCString::Strcmp(Value, TEXT("POSITIVE_ZERO")) == 0)
	{
		return FString::Printf(TEXT("%s SourceValue = 0.0;"), Type);
	}
	if (FCString::Strcmp(Value, TEXT("NEGATIVE_ZERO")) == 0)
	{
		return FString::Printf(TEXT("%s SourceValue = -0.0;"), Type);
	}
	return FCString::Strcmp(Source, TEXT("FLOAT32")) == 0
		? TEXT("float32 SourceValue = 1.40129846e-45f;")
		: TEXT("float SourceValue = 4.9406564584124654e-324;");
}

static FString IndependentFormNeedle(const TCHAR* Form)
{
	if (FCString::Strcmp(Form, TEXT("ASSIGNMENT")) == 0)
	{
		return TEXT("Converted = SourceValue;");
	}
	if (FCString::Strcmp(Form, TEXT("ARGUMENT")) == 0)
	{
		return TEXT("PassNumericBoundaryTarget");
	}
	if (FCString::Strcmp(Form, TEXT("RETURN")) == 0)
	{
		return TEXT("ReturnNumericBoundaryTarget");
	}
	return TEXT("(SourceValue);");
}

static FString IndependentReturnNeedle(const TCHAR* Target)
{
	if (FCString::Strcmp(Target, TEXT("FLOAT32")) == 0)
	{
		return TEXT("return ObserveFloat32Bits(Converted);");
	}
	if (FCString::Strcmp(Target, TEXT("FLOAT64")) == 0)
	{
		return TEXT("return ObserveFloat64Bits(Converted);");
	}
	return TEXT("return int(Converted);");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kSources[] = {TEXT("FLOAT32"), TEXT("FLOAT64")};
	static const TCHAR* const kTargets[] = {
		TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"), TEXT("UINT8"), TEXT("UINT16"), TEXT("UINT"),
		TEXT("UINT64"), TEXT("FLOAT32"), TEXT("FLOAT64")};
	static const TCHAR* const kForms[] = {
		TEXT("ASSIGNMENT"), TEXT("ARGUMENT"), TEXT("RETURN"), TEXT("EXPLICIT_CAST")};
	static const TCHAR* const kValues[] = {TEXT("POSITIVE_ZERO"), TEXT("NEGATIVE_ZERO"), TEXT("SUBNORMAL")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(240);
	for (int32 Index = 0; Index < 240; ++Index)
	{
		const TCHAR* const Source = kSources[Index / 120];
		const TCHAR* const Target = kTargets[(Index / 12) % 10];
		const TCHAR* const Form = kForms[(Index / 3) % 4];
		const TCHAR* const Value = kValues[Index % 3];
		const uint64 Bits = IndependentBits(Source, Target, Value);
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-CONV-FLOAT-FINITE-SPECIAL-%s-%s-%s-%s"), Source, Target, Form, Value);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bLimited = IndependentLimited(Target, Bits);
		Cell.bHost = !Cell.bLimited
			&& (FCString::Strcmp(Target, TEXT("FLOAT32")) == 0 || FCString::Strcmp(Target, TEXT("FLOAT64")) == 0);
		Cell.Expected = IndependentExpected(Target, Bits, Cell.bLimited);
		Cell.ValueNeedle = IndependentValueNeedle(Source, Value);
		Cell.FormNeedle = IndependentFormNeedle(Form);
		Cell.ReturnNeedle = IndependentReturnNeedle(Target);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ConvFloatFiniteSpecialGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ConvFloatFiniteSpecialGenerator]")
{
	using namespace ConvFloatFiniteSpecialGeneratorTestHelpers;

	using AngelscriptTest::Generate::EConvFloatFiniteSpecialForm;
	using AngelscriptTest::Generate::EConvFloatFiniteSpecialSource;
	using AngelscriptTest::Generate::EConvFloatFiniteSpecialTarget;
	using AngelscriptTest::Generate::EConvFloatFiniteSpecialValue;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FConvFloatFiniteSpecialGenerator;
	using AngelscriptTest::Generate::FConvFloatFiniteSpecialParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FConvFloatFiniteSpecialGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CONV-FLOAT-FINITE-SPECIAL")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangConvFloatFiniteSpecialFloat32Int8AssignmentPositiveZero")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ConvFloatFiniteSpecialGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ConvFloatFiniteSpecialGenerator dump path=%s cases=240 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 240);
	REQUIRE(Cases.Num() == 240);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ConvFloatFiniteSpecialGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	bool bFoundZeroCase = false;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
		if (Expected.bLimited)
		{
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].bLimitedObservation);
		}
		else
		{
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK_FALSE(Cases[Index].bLimitedObservation);
			if (Expected.bHost)
			{
				CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			}
			else
			{
				CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			}
		}
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.ValueNeedle));
		CHECK(GeneratedBody.Contains(Expected.FormNeedle));
		CHECK(GeneratedBody.Contains(Expected.ReturnNeedle));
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
	CHECK(bFoundZeroCase);

	FConvFloatFiniteSpecialParams DefaultParams;
	CHECK(Generator.BuildNumericBoundaryConversionSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildNumericBoundaryConversionSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildNumericBoundaryConversionSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Form = static_cast<EConvFloatFiniteSpecialForm>(4);
	CHECK(Generator.BuildNumericBoundaryConversionSource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CONV-FLOAT-FINITE-SPECIAL-")) == 240);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ConvFloatFiniteSpecialGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ConvFloatFiniteSpecialGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

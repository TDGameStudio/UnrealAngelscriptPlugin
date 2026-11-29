#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestConvNonfinitePreconversionGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ConvNonfinitePreconversionGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString TriggerNeedle;
	FString FormNeedle;
	FString SourceTypeNeedle;
	FString TargetTypeNeedle;
};

static FString IndependentTrigger(const TCHAR* Value)
{
	if (FCString::Strcmp(Value, TEXT("POSITIVE_INFINITY")) == 0)
	{
		return TEXT("SourceValue = Unit / Zero;");
	}
	if (FCString::Strcmp(Value, TEXT("NEGATIVE_INFINITY")) == 0)
	{
		return TEXT("SourceValue = -Unit / Zero;");
	}
	return TEXT("SourceValue = Zero / Zero;");
}

static FString IndependentFormNeedle(const TCHAR* Form, const TCHAR* TargetType, const TCHAR* Suffix)
{
	if (FCString::Strcmp(Form, TEXT("ASSIGNMENT")) == 0)
	{
		return TEXT("Converted = SourceValue;");
	}
	if (FCString::Strcmp(Form, TEXT("ARGUMENT")) == 0)
	{
		return FString::Printf(TEXT("Converted = PassNumeric%s(SourceValue);"), Suffix);
	}
	if (FCString::Strcmp(Form, TEXT("RETURN")) == 0)
	{
		return FString::Printf(TEXT("Converted = ReturnNumeric%s(SourceValue);"), Suffix);
	}
	return FString::Printf(TEXT("Converted = %s(SourceValue);"), TargetType);
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kSources[] = {TEXT("FLOAT32"), TEXT("FLOAT64")};
	static const TCHAR* const kTargets[] = {
		TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"),
		TEXT("UINT8"), TEXT("UINT16"), TEXT("UINT"), TEXT("UINT64"),
		TEXT("FLOAT32"), TEXT("FLOAT64")};
	static const TCHAR* const kForms[] = {
		TEXT("ASSIGNMENT"), TEXT("ARGUMENT"), TEXT("RETURN"), TEXT("EXPLICIT_CAST")};
	static const TCHAR* const kValues[] = {
		TEXT("POSITIVE_INFINITY"), TEXT("NEGATIVE_INFINITY"), TEXT("NAN")};
	static const TCHAR* const kSourceTypes[] = {TEXT("float"), TEXT("double")};
	static const TCHAR* const kTargetTypes[] = {
		TEXT("int8"), TEXT("int16"), TEXT("int"), TEXT("int64"),
		TEXT("uint8"), TEXT("uint16"), TEXT("uint"), TEXT("uint64"),
		TEXT("float"), TEXT("double")};
	static const TCHAR* const kSuffixes[] = {
		TEXT("Int8"), TEXT("Int16"), TEXT("Int"), TEXT("Int64"),
		TEXT("Uint8"), TEXT("Uint16"), TEXT("Uint"), TEXT("Uint64"),
		TEXT("Float"), TEXT("Double")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(240);
	for (int32 Index = 0; Index < 240; ++Index)
	{
		const int32 SourceIndex = Index / 120;
		const int32 TargetIndex = (Index / 12) % 10;
		const int32 FormIndex = (Index / 3) % 4;
		const int32 ValueIndex = Index % 3;
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-CONV-NONFINITE-PRECONVERSION-%s-%s-%s-%s"),
			kSources[SourceIndex],
			kTargets[TargetIndex],
			kForms[FormIndex],
			kValues[ValueIndex]);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.TriggerNeedle = IndependentTrigger(kValues[ValueIndex]);
		Cell.FormNeedle = IndependentFormNeedle(kForms[FormIndex], kTargetTypes[TargetIndex], kSuffixes[TargetIndex]);
		Cell.SourceTypeNeedle = FString::Printf(TEXT("%s SourceValue"), kSourceTypes[SourceIndex]);
		Cell.TargetTypeNeedle = FString::Printf(TEXT("%s Converted"), kTargetTypes[TargetIndex]);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ConvNonfinitePreconversionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ConvNonfinitePreconversionGenerator]")
{
	using namespace ConvNonfinitePreconversionGeneratorTestHelpers;

	using AngelscriptTest::Generate::EConvNonfiniteForm;
	using AngelscriptTest::Generate::EConvNonfiniteSource;
	using AngelscriptTest::Generate::EConvNonfiniteTarget;
	using AngelscriptTest::Generate::EConvNonfiniteValue;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FConvNonfinitePreconversionGenerator;
	using AngelscriptTest::Generate::FConvNonfinitePreconversionParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FConvNonfinitePreconversionGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CONV-NONFINITE-PRECONVERSION")));
	CHECK(MakeCanonicalEntryName(TEXT("LANG-CONV-NONFINITE-PRECONVERSION-FLOAT32-INT8-ASSIGNMENT-POSITIVE_INFINITY")) == FString(TEXT("EntryLangConvNonfinitePreconversionFloat32Int8AssignmentPositiveInfinity")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile = AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(
		TEXT("ConvNonfinitePreconversionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ConvNonfinitePreconversionGenerator dump path=%s cases=240 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 240);
	REQUIRE(Cases.Num() == 240);
	REQUIRE(ExpectedCells.Num() == 240);

	int32 FaultCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
		CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
		CHECK(Cases[Index].ExpectedException == FString(TEXT("Divide by zero")));
		CHECK(Generator.GetExpected(Expected.CaseId) == 0);
		CHECK_FALSE(Cases[Index].bLimitedObservation);
		++FaultCount;
	}
	CHECK(FaultCount == 240);

	const TCHAR* const ProbeCaseId = TEXT("LANG-CONV-NONFINITE-PRECONVERSION-FLOAT32-INT8-ASSIGNMENT-POSITIVE_INFINITY");
	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK(OwnedAgain == OwnedCase);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangConvNonfinitePreconversionFloat32Int8AssignmentPositiveInfinity()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangConvNonfinitePreconversionFloat32Int8AssignmentPositiveInfinity()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));
	CHECK(CountOccurrences(Aggregate, TEXT("int8 PassNumericInt8(int8 Value)")) == 1);
	CHECK(CountOccurrences(Aggregate, TEXT("float PassNumericFloat(float Value)")) == 1);

	FConvNonfinitePreconversionParams DefaultParams;
	const FString DefaultSingle = Generator.BuildNumericBoundaryConversionSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FConvNonfinitePreconversionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildNumericBoundaryConversionSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	const FString Representative = LoadGold(
		TEXT("LanguageGenerators/ConvNonfinitePreconversionGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.TriggerNeedle));
		CHECK(GeneratedBody.Contains(Expected.FormNeedle));
		CHECK(GeneratedBody.Contains(Expected.SourceTypeNeedle));
		CHECK(GeneratedBody.Contains(Expected.TargetTypeNeedle));
		CHECK(GeneratedBody.Contains(TEXT("return 0;")));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FConvNonfinitePreconversionParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildNumericBoundaryConversionSource(InvalidName).IsEmpty());
	FConvNonfinitePreconversionParams InvalidEnum = DefaultParams;
	InvalidEnum.Source = static_cast<EConvNonfiniteSource>(2);
	CHECK(Generator.BuildNumericBoundaryConversionSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CONV-NUMERIC-INT8-INT8-ASSIGNMENT-ZERO")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);
	CHECK(Generator.GetExpected(ProbeCaseId) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedException.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedException == FString(TEXT("Divide by zero")));
	CHECK_FALSE(Relisted[0].ExpectedReturn.IsSet());

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/ConvNonfinitePreconversionGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\ConvNonfinitePreconversionGenerator.as"))));
	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CONV-NONFINITE-PRECONVERSION-")) == 240);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 0);
	CHECK(CountOccurrences(Dump, TEXT("// Outcome: RuntimeException")) == 240);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		FString AggregateBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
		CHECK(DumpBody == AggregateBody);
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
		TEXT("C:/no-such-root/ConvNonfinitePreconversionGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ConvNonfinitePreconversionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

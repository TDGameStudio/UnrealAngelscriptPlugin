#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestConvAbiGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ConvAbiGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString TypeNeedle;
	FString OpNeedle;
	int32 Expected = 0;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CONV-ABI-FLOAT-FLOAT32-ARGUMENT");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static int32 IndependentExpected(const TCHAR* Storage, const TCHAR* Direction)
{
	if (FCString::Strcmp(Direction, TEXT("ARGUMENT")) != 0)
	{
		return 1;
	}
	return FCString::Strcmp(Storage, TEXT("FLOAT32")) == 0 ? 101 : 202;
}

static FString IndependentTypeNeedle(const TCHAR* Script)
{
	return FCString::Strcmp(Script, TEXT("DOUBLE")) == 0
		? TEXT("double Value = double(3.25);")
		: TEXT("float Value = float(3.25);");
}

static FString IndependentOpNeedle(const TCHAR* Script, const TCHAR* Direction, const FString& Qualifier)
{
	if (FCString::Strcmp(Direction, TEXT("ARGUMENT")) == 0)
	{
		return FString::Printf(TEXT("return CallAbi%s(Value);"), *Qualifier);
	}
	if (FCString::Strcmp(Direction, TEXT("RETURN")) == 0)
	{
		const TCHAR* const Type = FCString::Strcmp(Script, TEXT("DOUBLE")) == 0 ? TEXT("double") : TEXT("float");
		return FString::Printf(TEXT("%s Result = CallAbi%s();"), Type, *Qualifier);
	}
	return FString::Printf(TEXT("AbiValue%s = Input;"), *Qualifier);
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kScripts[] = {TEXT("FLOAT"), TEXT("DOUBLE")};
	static const TCHAR* const kStorages[] = {TEXT("FLOAT32"), TEXT("FLOAT64")};
	static const TCHAR* const kDirections[] = {TEXT("ARGUMENT"), TEXT("RETURN"), TEXT("PROPERTY")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(12);
	for (int32 Index = 0; Index < 12; ++Index)
	{
		const TCHAR* const Script = kScripts[Index / 6];
		const TCHAR* const Storage = kStorages[(Index / 3) % 2];
		const TCHAR* const Direction = kDirections[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CONV-ABI-%s-%s-%s"), Script, Storage, Direction);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		const FString Qualifier = Cell.EntryName.Mid(5);
		Cell.Expected = IndependentExpected(Storage, Direction);
		if (FCString::Strcmp(Direction, TEXT("ARGUMENT")) == 0)
		{
			Cell.TypeNeedle = IndependentTypeNeedle(Script);
		}
		else if (FCString::Strcmp(Direction, TEXT("RETURN")) == 0)
		{
			Cell.TypeNeedle = FCString::Strcmp(Script, TEXT("DOUBLE")) == 0
				? TEXT("double Result = CallAbi")
				: TEXT("float Result = CallAbi");
		}
		else
		{
			Cell.TypeNeedle = FCString::Strcmp(Script, TEXT("DOUBLE")) == 0
				? TEXT("double Input = double(6.5);")
				: TEXT("float Input = float(6.5);");
		}
		Cell.OpNeedle = IndependentOpNeedle(Script, Direction, Qualifier);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ConvAbiGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ConvAbiGenerator]")
{
	using namespace ConvAbiGeneratorTestHelpers;

	using AngelscriptTest::Generate::EConvAbiDirection;
	using AngelscriptTest::Generate::EConvAbiNativeStorage;
	using AngelscriptTest::Generate::EConvAbiScriptDeclaration;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FConvAbiGenerator;
	using AngelscriptTest::Generate::FConvAbiParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FConvAbiGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CONV-ABI")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangConvAbiFloatFloat32Argument")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile = AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ConvAbiGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ConvAbiGenerator dump path=%s cases=12 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 12);
	REQUIRE(Cases.Num() == 12);
	REQUIRE(ExpectedCells.Num() == 12);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative = LoadGold(TEXT("LanguageGenerators/ConvAbiGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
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
		CHECK(Cases[Index].bLimitedObservation);
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("ExpectedBits")));
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.TypeNeedle));
		CHECK(GeneratedBody.Contains(Expected.OpNeedle));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}
	CHECK(RejectCount == 0);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangConvAbiFloatFloat32Argument()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangConvAbiFloatFloat32Argument()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FConvAbiParams DefaultParams;
	const FString DefaultSingle = Generator.BuildAbiSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));
	FConvAbiParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildAbiSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildAbiSource(ProbeParams).Contains(TEXT("int Entry()")));

	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildAbiSource(ProbeParams).IsEmpty());
	FConvAbiParams InvalidEnum = DefaultParams;
	InvalidEnum.Direction = static_cast<EConvAbiDirection>(3);
	CHECK(Generator.BuildAbiSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == ExpectedCells[0].Expected);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CONV-ABI-")) == 12);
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

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ConvAbiGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ConvAbiGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnDirectionDefaultGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnDirectionDefaultGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 1;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-DIRECTION-DEFAULT-INT8-VALUE-NONE_EXPLICIT-GLOBAL");

static bool IndependentExactType(const TCHAR* Type)
{
	return FCString::Strcmp(Type, TEXT("INT")) == 0
		|| FCString::Strcmp(Type, TEXT("FLOAT32")) == 0
		|| FCString::Strcmp(Type, TEXT("FLOAT64")) == 0
		|| FCString::Strcmp(Type, TEXT("BOOL")) == 0;
}

static bool IndependentReject(const TCHAR* Type, const TCHAR* Direction, const TCHAR* State)
{
	if (FCString::Strcmp(State, TEXT("NONE_OMITTED")) == 0)
	{
		return true;
	}
	if (FCString::Strcmp(State, TEXT("PRESENT_OMITTED")) != 0)
	{
		return false;
	}
	if (FCString::Strcmp(Direction, TEXT("VALUE")) == 0)
	{
		return false;
	}
	if (FCString::Strcmp(Direction, TEXT("IN")) != 0)
	{
		return true;
	}
	return !IndependentExactType(Type);
}

static FString IndependentNeedle(const TCHAR* Type, const TCHAR* Direction, const TCHAR* State)
{
	if (FCString::Strcmp(Type, TEXT("FLOAT32")) == 0)
	{
		return TEXT("float32");
	}
	if (FCString::Strcmp(Type, TEXT("FLOAT64")) == 0)
	{
		return TEXT("float64");
	}
	if (FCString::Strcmp(Type, TEXT("BOOL")) == 0)
	{
		return TEXT("bool");
	}
	if (FCString::Strcmp(State, TEXT("PRESENT_OMITTED")) == 0
		|| FCString::Strcmp(State, TEXT("NONE_OMITTED")) == 0)
	{
		return TEXT("()");
	}
	if (FCString::Strcmp(Direction, TEXT("OUT")) == 0)
	{
		return TEXT("& out");
	}
	if (FCString::Strcmp(Direction, TEXT("INOUT")) == 0)
	{
		return TEXT("& inout");
	}
	if (FCString::Strcmp(Direction, TEXT("IN")) == 0)
	{
		return TEXT("& in");
	}
	return TEXT("int8");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kTypes[] = {
		TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"),
		TEXT("UINT8"), TEXT("UINT16"), TEXT("UINT"), TEXT("UINT64"),
		TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("BOOL")};
	static const TCHAR* const kDirections[] = {TEXT("VALUE"), TEXT("IN"), TEXT("OUT"), TEXT("INOUT")};
	static const TCHAR* const kStates[] = {
		TEXT("NONE_EXPLICIT"), TEXT("NONE_OMITTED"), TEXT("PRESENT_EXPLICIT"), TEXT("PRESENT_OMITTED")};
	static const TCHAR* const kTargets[] = {TEXT("GLOBAL"), TEXT("NAMESPACE_GLOBAL"), TEXT("INSTANCE_METHOD")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(528);
	for (int32 Index = 0; Index < 528; ++Index)
	{
		const TCHAR* const Type = kTypes[Index / 48];
		const TCHAR* const Direction = kDirections[(Index / 12) % 4];
		const TCHAR* const State = kStates[(Index / 3) % 4];
		const TCHAR* const Target = kTargets[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-FN-DIRECTION-DEFAULT-%s-%s-%s-%s"), Type, Direction, State, Target);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Type, Direction, State);
		Cell.Expected = Cell.bReject ? 0 : 1;
		Cell.Needle = IndependentNeedle(Type, Direction, State);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnDirectionDefaultGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnDirectionDefaultGenerator]")
{
	using namespace FnDirectionDefaultGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnDirectionDefaultDirection;
	using AngelscriptTest::Generate::EFnDirectionDefaultState;
	using AngelscriptTest::Generate::EFnDirectionDefaultTarget;
	using AngelscriptTest::Generate::EFnDirectionDefaultType;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnDirectionDefaultGenerator;
	using AngelscriptTest::Generate::FFnDirectionDefaultParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnDirectionDefaultGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-DIRECTION-DEFAULT")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnDirectionDefaultInt8ValueNoneExplicitGlobal")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnDirectionDefaultGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnDirectionDefaultGenerator dump path=%s cases=528 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 309);
	REQUIRE(Cases.Num() == 528);
	CHECK(RejectIds.Num() == 219);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnDirectionDefaultGenerator/RepresentativeSources.as"));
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
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == 1);
			CHECK(Generator.GetExpected(Expected.CaseId) == 1);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			CHECK(Aggregate.Contains(Expected.Needle));
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			if (Representative.Contains(Expected.EntryName))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 219);

	FFnDirectionDefaultParams DefaultParams;
	CHECK(Generator.BuildSource(DefaultParams).Contains(TEXT("int Entry()")));
	CHECK(Generator.BuildSource(DefaultParams).Contains(TEXT("int8")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.DefaultState = EFnDirectionDefaultState::NoneOmitted;
	CHECK(Generator.BuildSource(DefaultParams).IsEmpty());
	DefaultParams.DefaultState = static_cast<EFnDirectionDefaultState>(4);
	CHECK(Generator.BuildSource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-DIRECTION-DEFAULT-")) == 528);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 219);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnDirectionDefaultGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnDirectionDefaultGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

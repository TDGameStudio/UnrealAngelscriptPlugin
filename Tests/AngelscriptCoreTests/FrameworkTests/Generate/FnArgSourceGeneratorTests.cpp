#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnArgSourceGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnArgSourceGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
	bool bFault = false;
	bool bHost = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-ARG-SOURCE-VALUE-LITERAL");

static bool IndependentReject(const TCHAR* Direction, const TCHAR* Source)
{
	if (FCString::Strcmp(Source, TEXT("DERIVED_VIEW")) == 0)
	{
		return FCString::Strcmp(Direction, TEXT("VALUE")) != 0;
	}
	if (FCString::Strcmp(Direction, TEXT("VALUE")) == 0 || FCString::Strcmp(Direction, TEXT("IN")) == 0)
	{
		return false;
	}
	return FCString::Strcmp(Source, TEXT("LOCAL_LVALUE")) != 0
		&& FCString::Strcmp(Source, TEXT("FIELD")) != 0
		&& FCString::Strcmp(Source, TEXT("BASE_VIEW")) != 0;
}

static bool IndependentFault(const TCHAR* Source)
{
	return FCString::Strcmp(Source, TEXT("BASE_VIEW")) == 0
		|| FCString::Strcmp(Source, TEXT("DERIVED_VIEW")) == 0;
}

static int32 IndependentExpected(const TCHAR* Direction, const TCHAR* Source)
{
	if (IndependentReject(Direction, Source) || IndependentFault(Source))
	{
		return 0;
	}
	if (FCString::Strcmp(Direction, TEXT("OUT")) == 0 || FCString::Strcmp(Direction, TEXT("INOUT")) == 0)
	{
		return 18;
	}
	return FCString::Strcmp(Source, TEXT("NULL")) == 0 ? 1 : 7;
}

static FString IndependentNeedle(const TCHAR* Source)
{
	if (FCString::Strcmp(Source, TEXT("LITERAL")) == 0)
	{
		return TEXT("(7)");
	}
	if (FCString::Strcmp(Source, TEXT("LOCAL_LVALUE")) == 0)
	{
		return TEXT("int Value = 7;");
	}
	if (FCString::Strcmp(Source, TEXT("CONST_LOCAL")) == 0)
	{
		return TEXT("const int Value = 7;");
	}
	if (FCString::Strcmp(Source, TEXT("GLOBAL_CONST")) == 0)
	{
		return TEXT("GlobalConstValue");
	}
	if (FCString::Strcmp(Source, TEXT("FIELD")) == 0)
	{
		return TEXT("Holder.Value");
	}
	if (FCString::Strcmp(Source, TEXT("FUNCTION_RETURN")) == 0)
	{
		return TEXT("ProvideValue()");
	}
	if (FCString::Strcmp(Source, TEXT("ARITHMETIC_EXPRESSION")) == 0)
	{
		return TEXT("3 + 4");
	}
	if (FCString::Strcmp(Source, TEXT("CONDITIONAL_EXPRESSION")) == 0)
	{
		return TEXT("true ? 7 : 8");
	}
	if (FCString::Strcmp(Source, TEXT("NULL")) == 0)
	{
		return TEXT("FNativeCaseReference");
	}
	if (FCString::Strcmp(Source, TEXT("BASE_VIEW")) == 0)
	{
		return TEXT("FBase Value;");
	}
	return TEXT("FDerived Value;");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kDirections[] = {TEXT("VALUE"), TEXT("IN"), TEXT("OUT"), TEXT("INOUT")};
	static const TCHAR* const kSources[] = {
		TEXT("LITERAL"), TEXT("LOCAL_LVALUE"), TEXT("CONST_LOCAL"), TEXT("GLOBAL_CONST"),
		TEXT("FIELD"), TEXT("FUNCTION_RETURN"), TEXT("ARITHMETIC_EXPRESSION"),
		TEXT("CONDITIONAL_EXPRESSION"), TEXT("NULL"), TEXT("BASE_VIEW"), TEXT("DERIVED_VIEW")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(44);
	for (int32 Index = 0; Index < 44; ++Index)
	{
		const TCHAR* const Direction = kDirections[Index / 11];
		const TCHAR* const Source = kSources[Index % 11];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FN-ARG-SOURCE-%s-%s"), Direction, Source);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Direction, Source);
		Cell.bFault = !Cell.bReject && IndependentFault(Source);
		Cell.bHost = !Cell.bReject && !Cell.bFault && FCString::Strcmp(Source, TEXT("NULL")) == 0;
		Cell.Expected = IndependentExpected(Direction, Source);
		Cell.Needle = IndependentNeedle(Source);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnArgSourceGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnArgSourceGenerator]")
{
	using namespace FnArgSourceGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnArgSourceDirection;
	using AngelscriptTest::Generate::EFnArgSourceSource;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnArgSourceGenerator;
	using AngelscriptTest::Generate::FFnArgSourceParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnArgSourceGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-ARG-SOURCE")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnArgSourceValueLiteral")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnArgSourceGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnArgSourceGenerator dump path=%s cases=44 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 27);
	REQUIRE(Cases.Num() == 44);
	CHECK(RejectIds.Num() == 17);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(CountOccurrences(Aggregate, TEXT("const int GlobalConstValue = 7;")) == 1);
	CHECK(CountOccurrences(Aggregate, TEXT("class FDerived : FBase")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnArgSourceGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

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
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
		}
		else if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK(Cases[Index].ExpectedException == FString(TEXT("Null pointer access")));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			if (Expected.bHost)
			{
				CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
				CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("FNativeCaseReference")));
			}
			else
			{
				CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			}
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			if (Representative.Contains(Expected.EntryName))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 17);
	CHECK(FaultCount == 5);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangFnArgSourceValueLiteral()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangFnArgSourceValueLiteral()")));

	FFnArgSourceParams DefaultParams;
	CHECK(Generator.BuildArgumentSource(DefaultParams).Contains(TEXT("int Entry()")));
	CHECK(Generator.BuildArgumentSource(DefaultParams).Contains(TEXT("return Probe(7);")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildArgumentSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildArgumentSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Direction = EFnArgSourceDirection::Out;
	CHECK(Generator.BuildArgumentSource(DefaultParams).IsEmpty());
	DefaultParams.Direction = static_cast<EFnArgSourceDirection>(4);
	CHECK(Generator.BuildArgumentSource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == 7);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-ARG-SOURCE-")) == 44);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 17);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnArgSourceGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnArgSourceGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

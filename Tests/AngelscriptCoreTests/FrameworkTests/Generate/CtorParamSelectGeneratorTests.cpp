#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestCtorParamSelectGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace CtorParamSelectGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CTOR-PARAM-SELECT-ONE-EXACT-INT8");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static bool IndependentSupportsPromotion(const TCHAR* Type)
{
	return FCString::Strcmp(Type, TEXT("INT8")) == 0
		|| FCString::Strcmp(Type, TEXT("INT16")) == 0
		|| FCString::Strcmp(Type, TEXT("INT")) == 0
		|| FCString::Strcmp(Type, TEXT("UINT8")) == 0
		|| FCString::Strcmp(Type, TEXT("UINT16")) == 0
		|| FCString::Strcmp(Type, TEXT("UINT")) == 0
		|| FCString::Strcmp(Type, TEXT("FLOAT32")) == 0
		|| FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0;
}

static bool IndependentReject(const TCHAR* Selection, const TCHAR* Type)
{
	if (FCString::Strcmp(Selection, TEXT("AMBIGUOUS")) == 0
		|| FCString::Strcmp(Selection, TEXT("MISSING")) == 0)
	{
		return true;
	}
	return FCString::Strcmp(Selection, TEXT("PROMOTION")) == 0 && !IndependentSupportsPromotion(Type);
}

static int32 IndependentArityCount(const TCHAR* Arity)
{
	if (FCString::Strcmp(Arity, TEXT("TWO")) == 0)
	{
		return 2;
	}
	if (FCString::Strcmp(Arity, TEXT("FIVE")) == 0)
	{
		return 5;
	}
	if (FCString::Strcmp(Arity, TEXT("SIXTEEN")) == 0)
	{
		return 16;
	}
	return 1;
}

static int32 IndependentExpected(const TCHAR* Arity, const TCHAR* Type)
{
	const int32 Count = IndependentArityCount(Arity);
	int32 Result = 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Result += (FCString::Strcmp(Type, TEXT("BOOL")) == 0) ? ((Index % 2 == 0) ? 1 : 0) : (Index + 1);
	}
	return Result;
}

static FString Compact(const TCHAR* Token)
{
	FString Text(Token);
	Text.ReplaceInline(TEXT("_"), TEXT(""));
	return Text;
}

static FString IndependentNeedle(const TCHAR* Arity, const TCHAR* Selection, const TCHAR* Type)
{
	return FString::Printf(
		TEXT("FConstructorProbe%s%s%s"),
		*Compact(Arity),
		*Compact(Selection),
		*Compact(Type));
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kArities[] = {TEXT("ONE"), TEXT("TWO"), TEXT("FIVE"), TEXT("SIXTEEN")};
	static const TCHAR* const kSelections[] = {
		TEXT("EXACT"), TEXT("PROMOTION"), TEXT("EXPLICIT_CONVERSION"), TEXT("AMBIGUOUS"), TEXT("MISSING")};
	static const TCHAR* const kTypes[] = {
		TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"), TEXT("UINT8"), TEXT("UINT16"), TEXT("UINT"),
		TEXT("UINT64"), TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("BOOL"), TEXT("ENUM"), TEXT("TYPEDEF"),
		TEXT("SCRIPT_VALUE"), TEXT("NATIVE_VALUE")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(300);
	for (int32 Index = 0; Index < 300; ++Index)
	{
		const TCHAR* const Arity = kArities[Index / 75];
		const TCHAR* const Selection = kSelections[(Index / 15) % 5];
		const TCHAR* const Type = kTypes[Index % 15];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CTOR-PARAM-SELECT-%s-%s-%s"), Arity, Selection, Type);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Selection, Type);
		Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Arity, Type);
		Cell.Needle = IndependentNeedle(Arity, Selection, Type);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.CtorParamSelectGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][CtorParamSelectGenerator]")
{
	using namespace CtorParamSelectGeneratorTestHelpers;

	using AngelscriptTest::Generate::ECtorParamSelectArity;
	using AngelscriptTest::Generate::ECtorParamSelectSelection;
	using AngelscriptTest::Generate::ECtorParamSelectType;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FCtorParamSelectGenerator;
	using AngelscriptTest::Generate::FCtorParamSelectParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FCtorParamSelectGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CTOR-PARAM-SELECT")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangCtorParamSelectOneExactInt8")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("CtorParamSelectGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("CtorParamSelectGenerator dump path=%s cases=300 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 152);
	REQUIRE(Cases.Num() == 300);
	CHECK(RejectIds.Num() == 148);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangCtorParamSelectOneExactInt8()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangCtorParamSelectOneAmbiguousInt8()")));
	CHECK(CountOccurrences(Aggregate, TEXT("typedef int NativeCaseAlias;")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/CtorParamSelectGenerator/RepresentativeSources.as"));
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
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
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
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Cases[Index].ExpectedException.IsEmpty());
			CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("constructor-parameter")));
			CHECK_FALSE(Cases[Index].bLimitedObservation);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 148);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);

	FCtorParamSelectParams DefaultParams;
	CHECK(Generator.BuildConstructorParameterSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildConstructorParameterSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildConstructorParameterSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Selection = ECtorParamSelectSelection::Ambiguous;
	CHECK(Generator.BuildConstructorParameterSource(DefaultParams).IsEmpty());
	DefaultParams.Selection = ECtorParamSelectSelection::Exact;
	DefaultParams.Type = static_cast<ECtorParamSelectType>(15);
	CHECK(Generator.BuildConstructorParameterSource(DefaultParams).IsEmpty());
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
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CTOR-PARAM-SELECT-")) == 300);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 148);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/CtorParamSelectGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("CtorParamSelectGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

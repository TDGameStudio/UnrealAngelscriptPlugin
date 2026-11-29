#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnDefaultsGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnDefaultsGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-DEFAULTS-NONE-FINAL_ONE-GLOBAL");

static int32 IndependentOptionalCount(const TCHAR* Pattern)
{
	if (FCString::Strcmp(Pattern, TEXT("FINAL_ONE")) == 0)
	{
		return 1;
	}
	if (FCString::Strcmp(Pattern, TEXT("FINAL_MANY")) == 0)
	{
		return 2;
	}
	if (FCString::Strcmp(Pattern, TEXT("ALL_OPTIONAL")) == 0
		|| FCString::Strcmp(Pattern, TEXT("EXPLICIT_OVERRIDE")) == 0
		|| FCString::Strcmp(Pattern, TEXT("MIXED_OMITTED_PROVIDED")) == 0)
	{
		return 3;
	}
	return 0;
}

static int32 IndependentOmitted(const TCHAR* Omission)
{
	if (FCString::Strcmp(Omission, TEXT("ONE")) == 0)
	{
		return 1;
	}
	if (FCString::Strcmp(Omission, TEXT("MANY")) == 0)
	{
		return 2;
	}
	return 0;
}

static bool IndependentReject(const TCHAR* Omission, const TCHAR* Pattern)
{
	const int32 Omitted = IndependentOmitted(Omission);
	if (FCString::Strcmp(Pattern, TEXT("TYPE_INVALID")) == 0)
	{
		return false;
	}
	if (FCString::Strcmp(Pattern, TEXT("EARLIER_PARAMETER_REFERENCE_INVALID")) == 0)
	{
		return Omitted > 1;
	}
	if (FCString::Strcmp(Pattern, TEXT("NON_TRAILING_INVALID")) == 0)
	{
		return true;
	}
	return Omitted > IndependentOptionalCount(Pattern);
}

static int32 IndependentExpected(const TCHAR* Omission, const TCHAR* Pattern)
{
	if (IndependentReject(Omission, Pattern))
	{
		return 0;
	}
	if (FCString::Strcmp(Pattern, TEXT("MIXED_OMITTED_PROVIDED")) == 0)
	{
		if (FCString::Strcmp(Omission, TEXT("NONE")) == 0)
		{
			return 456;
		}
		if (FCString::Strcmp(Omission, TEXT("ONE")) == 0)
		{
			return 426;
		}
		return 126;
	}
	if (FCString::Strcmp(Omission, TEXT("NONE")) == 0)
	{
		return 456;
	}
	if (FCString::Strcmp(Omission, TEXT("ONE")) == 0)
	{
		return 453;
	}
	return 423;
}

static FString IndependentNeedle(const TCHAR* Omission, const TCHAR* Pattern)
{
	if (FCString::Strcmp(Pattern, TEXT("TYPE_INVALID")) == 0)
	{
		return TEXT("UnknownDefault");
	}
	if (FCString::Strcmp(Pattern, TEXT("EARLIER_PARAMETER_REFERENCE_INVALID")) == 0)
	{
		return TEXT("int B = A");
	}
	if (FCString::Strcmp(Pattern, TEXT("NON_TRAILING_INVALID")) == 0)
	{
		return TEXT("int A = 1, int B, int C = 3");
	}
	if (FCString::Strcmp(Pattern, TEXT("MIXED_OMITTED_PROVIDED")) == 0)
	{
		return FCString::Strcmp(Omission, TEXT("MANY")) == 0 ? TEXT("C: 6") : TEXT("A: 4");
	}
	if (FCString::Strcmp(Pattern, TEXT("FINAL_ONE")) == 0)
	{
		return TEXT("int C = 3");
	}
	return TEXT("A * 100 + B * 10 + C");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kOmissions[] = {TEXT("NONE"), TEXT("ONE"), TEXT("MANY")};
	static const TCHAR* const kPatterns[] = {
		TEXT("FINAL_ONE"), TEXT("FINAL_MANY"), TEXT("ALL_OPTIONAL"), TEXT("EXPLICIT_OVERRIDE"),
		TEXT("MIXED_OMITTED_PROVIDED"), TEXT("NON_TRAILING_INVALID"), TEXT("TYPE_INVALID"),
		TEXT("EARLIER_PARAMETER_REFERENCE_INVALID")};
	static const TCHAR* const kTargets[] = {TEXT("GLOBAL"), TEXT("NAMESPACE_GLOBAL"), TEXT("INSTANCE_METHOD")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(72);
	for (int32 Index = 0; Index < 72; ++Index)
	{
		const TCHAR* const Omission = kOmissions[Index / 24];
		const TCHAR* const Pattern = kPatterns[(Index / 3) % 8];
		const TCHAR* const Target = kTargets[Index % 3];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FN-DEFAULTS-%s-%s-%s"), Omission, Pattern, Target);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Omission, Pattern);
		Cell.Expected = IndependentExpected(Omission, Pattern);
		Cell.Needle = IndependentNeedle(Omission, Pattern);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnDefaultsGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnDefaultsGenerator]")
{
	using namespace FnDefaultsGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnDefaultsOmission;
	using AngelscriptTest::Generate::EFnDefaultsPattern;
	using AngelscriptTest::Generate::EFnDefaultsTarget;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnDefaultsGenerator;
	using AngelscriptTest::Generate::FFnDefaultsParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnDefaultsGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-DEFAULTS")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnDefaultsNoneFinalOneGlobal")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnDefaultsGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnDefaultsGenerator dump path=%s cases=72 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 57);
	REQUIRE(Cases.Num() == 72);
	CHECK(RejectIds.Num() == 15);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnDefaultsGenerator/RepresentativeSources.as"));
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
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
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
	CHECK(RejectCount == 15);

	FFnDefaultsParams DefaultParams;
	CHECK(Generator.BuildDefaultArgumentSource(DefaultParams).Contains(TEXT("int Entry()")));
	CHECK(Generator.BuildDefaultArgumentSource(DefaultParams).Contains(TEXT("4, 5, 6")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildDefaultArgumentSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildDefaultArgumentSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Omission = EFnDefaultsOmission::Many;
	CHECK(Generator.BuildDefaultArgumentSource(DefaultParams).IsEmpty());
	DefaultParams.Pattern = static_cast<EFnDefaultsPattern>(8);
	CHECK(Generator.BuildDefaultArgumentSource(DefaultParams).IsEmpty());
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
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-DEFAULTS-")) == 72);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 15);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnDefaultsGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnDefaultsGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

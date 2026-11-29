#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnOverloadGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnOverloadGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-OVERLOAD-TYPE-EXACT");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

static int32 IndependentMarker(const TCHAR* Discriminator, const TCHAR* Outcome)
{
	const int32 Base =
		FCString::Strcmp(Discriminator, TEXT("TYPE")) == 0 ? 100
		: FCString::Strcmp(Discriminator, TEXT("ARITY")) == 0 ? 200
		: FCString::Strcmp(Discriminator, TEXT("CONST")) == 0 ? 300
		: FCString::Strcmp(Discriminator, TEXT("DIRECTION")) == 0 ? 400
		: FCString::Strcmp(Discriminator, TEXT("NAMESPACE")) == 0 ? 500
		: FCString::Strcmp(Discriminator, TEXT("DEFAULT")) == 0 ? 600
		: 700;
	return Base + (FCString::Strcmp(Outcome, TEXT("EXACT")) == 0 ? 1 : 2);
}

static FString IndependentNeedle(const TCHAR* Discriminator, const TCHAR* Outcome)
{
	if (FCString::Strcmp(Discriminator, TEXT("TYPE")) == 0 || FCString::Strcmp(Discriminator, TEXT("CONVERSION")) == 0)
	{
		if (FCString::Strcmp(Outcome, TEXT("EXACT")) == 0)
		{
			return FCString::Strcmp(Discriminator, TEXT("CONVERSION")) == 0
				? TEXT("int(7)")
				: TEXT("(7);");
		}
		if (FCString::Strcmp(Outcome, TEXT("PROMOTION")) == 0)
		{
			return TEXT("double Value");
		}
		if (FCString::Strcmp(Outcome, TEXT("AMBIGUOUS")) == 0)
		{
			return TEXT("float Value");
		}
		return TEXT("(true);");
	}
	if (FCString::Strcmp(Discriminator, TEXT("ARITY")) == 0 || FCString::Strcmp(Discriminator, TEXT("DEFAULT")) == 0)
	{
		if (FCString::Strcmp(Outcome, TEXT("EXACT")) == 0)
		{
			return TEXT("(3, 4);");
		}
		if (FCString::Strcmp(Outcome, TEXT("PROMOTION")) == 0)
		{
			return TEXT("double Left, double Right");
		}
		if (FCString::Strcmp(Outcome, TEXT("AMBIGUOUS")) == 0)
		{
			return TEXT("int Extra = 2");
		}
		return FCString::Strcmp(Discriminator, TEXT("DEFAULT")) == 0
			? TEXT("();")
			: TEXT("(1, 2, 3);");
	}
	if (FCString::Strcmp(Discriminator, TEXT("CONST")) == 0)
	{
		return TEXT("Owner.Invoke();");
	}
	if (FCString::Strcmp(Discriminator, TEXT("DIRECTION")) == 0)
	{
		if (FCString::Strcmp(Outcome, TEXT("MISSING")) == 0)
		{
			return TEXT("int& out Value");
		}
		return TEXT("& in Value");
	}
	if (FCString::Strcmp(Outcome, TEXT("MISSING")) == 0)
	{
		return TEXT("Missing::Probe(7);");
	}
	return TEXT("namespace A");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kDiscriminators[] = {
		TEXT("TYPE"), TEXT("ARITY"), TEXT("CONST"), TEXT("DIRECTION"),
		TEXT("NAMESPACE"), TEXT("DEFAULT"), TEXT("CONVERSION")};
	static const TCHAR* const kOutcomes[] = {
		TEXT("EXACT"), TEXT("PROMOTION"), TEXT("AMBIGUOUS"), TEXT("MISSING")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(28);
	for (int32 Index = 0; Index < 28; ++Index)
	{
		const TCHAR* const Discriminator = kDiscriminators[Index / 4];
		const TCHAR* const Outcome = kOutcomes[Index % 4];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FN-OVERLOAD-%s-%s"), Discriminator, Outcome);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = FCString::Strcmp(Outcome, TEXT("AMBIGUOUS")) == 0
			|| FCString::Strcmp(Outcome, TEXT("MISSING")) == 0;
		Cell.Expected = Cell.bReject ? 0 : IndependentMarker(Discriminator, Outcome);
		Cell.Needle = IndependentNeedle(Discriminator, Outcome);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnOverloadGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnOverloadGenerator]")
{
	using namespace FnOverloadGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnOverloadDiscriminator;
	using AngelscriptTest::Generate::EFnOverloadOutcome;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnOverloadGenerator;
	using AngelscriptTest::Generate::FFnOverloadParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnOverloadGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-OVERLOAD")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnOverloadTypeExact")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnOverloadGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnOverloadGenerator dump path=%s cases=28 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 14);
	REQUIRE(Cases.Num() == 28);
	CHECK(RejectIds.Num() == 14);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangFnOverloadTypeExact()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangFnOverloadTypeAmbiguous()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnOverloadGenerator/RepresentativeSources.as"));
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
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			const FString Isolated = Generator.BuildCaseSource(Expected.CaseId);
			CHECK(Isolated.Contains(Expected.Needle));
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 14);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangFnOverloadTypeExact()")));

	FFnOverloadParams DefaultParams;
	CHECK(Generator.BuildOverloadSource(DefaultParams).Contains(TEXT("int Entry()")));
	FFnOverloadParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildOverloadSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildOverloadSource(ProbeParams).Contains(TEXT("int Entry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildOverloadSource(ProbeParams).IsEmpty());
	FFnOverloadParams InvalidEnum = DefaultParams;
	InvalidEnum.Discriminator = static_cast<EFnOverloadDiscriminator>(7);
	CHECK(Generator.BuildOverloadSource(InvalidEnum).IsEmpty());
	FFnOverloadParams RejectParams = DefaultParams;
	RejectParams.Outcome = EFnOverloadOutcome::Ambiguous;
	CHECK(Generator.BuildOverloadSource(RejectParams).IsEmpty());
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
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-OVERLOAD-")) == 28);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 14);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		if (!Expected.bReject)
		{
			FString AggregateBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
			CHECK(DumpBody == AggregateBody);
		}
	}
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnOverloadGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnOverloadGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

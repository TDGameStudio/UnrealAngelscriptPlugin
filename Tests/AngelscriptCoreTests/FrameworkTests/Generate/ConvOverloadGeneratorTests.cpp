#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestConvOverloadGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ConvOverloadGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString SourceNeedle;
	FString ContextNeedle;
	int32 Expected = 0;
	bool bReject = false;
};

static int32 IndependentSourceMarker(const TCHAR* Conversion)
{
	if (FCString::Strcmp(Conversion, TEXT("IDENTITY")) == 0)
	{
		return 11;
	}
	if (FCString::Strcmp(Conversion, TEXT("PROMOTION")) == 0)
	{
		return 12;
	}
	if (FCString::Strcmp(Conversion, TEXT("NARROWING")) == 0)
	{
		return 13;
	}
	if (FCString::Strcmp(Conversion, TEXT("CONSTRUCTOR")) == 0)
	{
		return 14;
	}
	if (FCString::Strcmp(Conversion, TEXT("OPERATOR")) == 0)
	{
		return 15;
	}
	return -1;
}

static int32 IndependentSelectedMarker(const TCHAR* Conversion, const TCHAR* Outcome)
{
	if (FCString::Strcmp(Outcome, TEXT("EXACT")) == 0)
	{
		return IndependentSourceMarker(Conversion);
	}
	if (FCString::Strcmp(Conversion, TEXT("CONSTRUCTOR")) == 0)
	{
		return 114;
	}
	if (FCString::Strcmp(Conversion, TEXT("OPERATOR")) == 0)
	{
		return 215;
	}
	return IndependentSourceMarker(Conversion);
}

static int32 IndependentExpected(const TCHAR* Context, const TCHAR* Conversion, const TCHAR* Outcome)
{
	const int32 Marker = IndependentSelectedMarker(Conversion, Outcome);
	if (FCString::Strcmp(Context, TEXT("OVERLOAD")) == 0)
	{
		return Marker + 100;
	}
	if (FCString::Strcmp(Context, TEXT("OPERATOR")) == 0)
	{
		return Marker + 7;
	}
	if (FCString::Strcmp(Context, TEXT("DEFAULT_ARGUMENT")) == 0)
	{
		return Marker + 5;
	}
	if (FCString::Strcmp(Context, TEXT("INDEX")) == 0)
	{
		return Marker + 1;
	}
	return Marker;
}

static FString IndependentSourceNeedle(const TCHAR* Conversion)
{
	if (FCString::Strcmp(Conversion, TEXT("IDENTITY")) == 0)
	{
		return TEXT("int SourceValue = 11;");
	}
	if (FCString::Strcmp(Conversion, TEXT("PROMOTION")) == 0)
	{
		return TEXT("int8 SourceValue = 12;");
	}
	if (FCString::Strcmp(Conversion, TEXT("NARROWING")) == 0)
	{
		return TEXT("int64 SourceValue = 13;");
	}
	if (FCString::Strcmp(Conversion, TEXT("CONSTRUCTOR")) == 0)
	{
		return TEXT("int SourceValue = 14;");
	}
	if (FCString::Strcmp(Conversion, TEXT("OPERATOR")) == 0)
	{
		return TEXT("SourceValue(15);");
	}
	return TEXT("SourceValue = nullptr;");
}

static FString IndependentContextNeedle(const TCHAR* Context, const TCHAR* Outcome)
{
	if (FCString::Strcmp(Outcome, TEXT("AMBIGUOUS")) == 0)
	{
		if (FCString::Strcmp(Context, TEXT("OVERLOAD")) == 0)
		{
			return TEXT("SelectAmbiguousResolution");
		}
		if (FCString::Strcmp(Context, TEXT("OPERATOR")) == 0)
		{
			return TEXT("Context + SourceValue;");
		}
		if (FCString::Strcmp(Context, TEXT("DEFAULT_ARGUMENT")) == 0)
		{
			return TEXT("DefaultAmbiguous");
		}
		if (FCString::Strcmp(Context, TEXT("PROPERTY")) == 0)
		{
			return TEXT("Holder.Value = SourceValue;");
		}
		if (FCString::Strcmp(Context, TEXT("INDEX")) == 0)
		{
			return TEXT("Index[SourceValue]");
		}
		return TEXT("SelectAmbiguousResolution");
	}
	if (FCString::Strcmp(Outcome, TEXT("REJECTED")) == 0)
	{
		if (FCString::Strcmp(Context, TEXT("OVERLOAD")) == 0)
		{
			return TEXT("SelectRejectedResolution");
		}
		if (FCString::Strcmp(Context, TEXT("OPERATOR")) == 0)
		{
			return TEXT("Context + SourceValue;");
		}
		if (FCString::Strcmp(Context, TEXT("DEFAULT_ARGUMENT")) == 0)
		{
			return TEXT("DefaultRejectedResolution");
		}
		if (FCString::Strcmp(Context, TEXT("PROPERTY")) == 0)
		{
			return TEXT("Holder.Value = SourceValue;");
		}
		if (FCString::Strcmp(Context, TEXT("INDEX")) == 0)
		{
			return TEXT("Index[SourceValue]");
		}
		return TEXT("TargetValue = true ? SourceValue : TargetValue;");
	}
	if (FCString::Strcmp(Context, TEXT("OVERLOAD")) == 0)
	{
		return TEXT("SelectResolution");
	}
	if (FCString::Strcmp(Context, TEXT("OPERATOR")) == 0)
	{
		return TEXT("Context + SourceValue;");
	}
	if (FCString::Strcmp(Context, TEXT("DEFAULT_ARGUMENT")) == 0)
	{
		return TEXT("DefaultResolution");
	}
	if (FCString::Strcmp(Context, TEXT("PROPERTY")) == 0)
	{
		return TEXT("Holder.Value = SourceValue;");
	}
	if (FCString::Strcmp(Context, TEXT("INDEX")) == 0)
	{
		return TEXT("Index[SourceValue]");
	}
	return TEXT("true ? SourceValue :");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kContexts[] = {
		TEXT("OVERLOAD"), TEXT("OPERATOR"), TEXT("DEFAULT_ARGUMENT"),
		TEXT("PROPERTY"), TEXT("INDEX"), TEXT("CONDITIONAL")};
	static const TCHAR* const kConversions[] = {
		TEXT("IDENTITY"), TEXT("PROMOTION"), TEXT("NARROWING"),
		TEXT("CONSTRUCTOR"), TEXT("OPERATOR"), TEXT("REFERENCE_CAST")};
	static const TCHAR* const kOutcomes[] = {
		TEXT("EXACT"), TEXT("SELECTED_CONVERSION"), TEXT("AMBIGUOUS"), TEXT("REJECTED")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(144);
	for (int32 Index = 0; Index < 144; ++Index)
	{
		const TCHAR* const Context = kContexts[Index / 24];
		const TCHAR* const Conversion = kConversions[(Index / 4) % 6];
		const TCHAR* const Outcome = kOutcomes[Index % 4];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CONV-OVERLOAD-%s-%s-%s"), Context, Conversion, Outcome);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = FCString::Strcmp(Outcome, TEXT("AMBIGUOUS")) == 0
			|| FCString::Strcmp(Outcome, TEXT("REJECTED")) == 0;
		Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Context, Conversion, Outcome);
		Cell.SourceNeedle = IndependentSourceNeedle(Conversion);
		Cell.ContextNeedle = IndependentContextNeedle(Context, Outcome);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ConvOverloadGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ConvOverloadGenerator]")
{
	using namespace ConvOverloadGeneratorTestHelpers;

	using AngelscriptTest::Generate::EConvOverloadContext;
	using AngelscriptTest::Generate::EConvOverloadConversion;
	using AngelscriptTest::Generate::EConvOverloadOutcome;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FConvOverloadGenerator;
	using AngelscriptTest::Generate::FConvOverloadParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FConvOverloadGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CONV-OVERLOAD")));
	CHECK(MakeCanonicalEntryName(TEXT("LANG-CONV-OVERLOAD-OVERLOAD-IDENTITY-EXACT")) == FString(TEXT("EntryLangConvOverloadOverloadIdentityExact")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile = AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ConvOverloadGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ConvOverloadGenerator dump path=%s cases=144 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 72);
	REQUIRE(Cases.Num() == 144);
	CHECK(RejectIds.Num() == 72);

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
			CHECK(RejectSource.Contains(Expected.ContextNeedle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
	}
	CHECK(RejectCount == 72);

	const TCHAR* const ProbeCaseId = TEXT("LANG-CONV-OVERLOAD-OVERLOAD-IDENTITY-EXACT");
	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK(OwnedAgain == OwnedCase);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangConvOverloadOverloadIdentityExact()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangConvOverloadOverloadIdentityExact()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FConvOverloadParams DefaultParams;
	const FString DefaultSingle = Generator.BuildResolutionSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FConvOverloadParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildResolutionSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	const FString Representative = LoadGold(TEXT("LanguageGenerators/ConvOverloadGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.SourceNeedle));
		CHECK(GeneratedBody.Contains(Expected.ContextNeedle));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FConvOverloadParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildResolutionSource(InvalidName).IsEmpty());
	FConvOverloadParams InvalidEnum = DefaultParams;
	InvalidEnum.Context = static_cast<EConvOverloadContext>(6);
	CHECK(Generator.BuildResolutionSource(InvalidEnum).IsEmpty());
	FConvOverloadParams RejectParams = DefaultParams;
	RejectParams.Outcome = EConvOverloadOutcome::Ambiguous;
	CHECK(Generator.BuildResolutionSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CONV-NUMERIC-INT8-INT8-ASSIGNMENT-ZERO")).IsEmpty());
	CHECK(Generator.BuildRejectSource(ProbeCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == ExpectedCells[0].Expected);

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/ConvOverloadGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\ConvOverloadGenerator.as"))));
	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CONV-OVERLOAD-")) == 144);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 72);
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

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ConvOverloadGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ConvOverloadGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

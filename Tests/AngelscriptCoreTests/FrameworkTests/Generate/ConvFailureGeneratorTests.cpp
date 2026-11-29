#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestConvFailureGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ConvFailureGeneratorTestHelpers
{
enum class ECellKind : uint8
{
	Normal,
	Fault,
	Reject,
};

struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	FString Exception;
	ECellKind Kind = ECellKind::Reject;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CONV-FAILURE-AMBIGUOUS_CONSTRUCTOR-FRESH_MODULE");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CONV-ABI-FLOAT-FLOAT32-ARGUMENT");

static ECellKind IndependentKind(const TCHAR* Failure)
{
	if (FCString::Strcmp(Failure, TEXT("AMBIGUOUS_CONSTRUCTOR")) == 0
		|| FCString::Strcmp(Failure, TEXT("AMBIGUOUS_OPERATOR")) == 0)
	{
		return ECellKind::Normal;
	}
	if (FCString::Strcmp(Failure, TEXT("NULL_VALUE_TARGET")) == 0
		|| FCString::Strcmp(Failure, TEXT("CONVERSION_EXCEPTION")) == 0
		|| FCString::Strcmp(Failure, TEXT("CONSTRUCTOR_EXCEPTION")) == 0)
	{
		return ECellKind::Fault;
	}
	return ECellKind::Reject;
}

static FString IndependentException(const TCHAR* Failure)
{
	if (FCString::Strcmp(Failure, TEXT("NULL_VALUE_TARGET")) == 0)
	{
		return TEXT("Null pointer access");
	}
	if (FCString::Strcmp(Failure, TEXT("CONVERSION_EXCEPTION")) == 0
		|| FCString::Strcmp(Failure, TEXT("CONSTRUCTOR_EXCEPTION")) == 0)
	{
		return TEXT("Divide by zero");
	}
	return FString();
}

static FString IndependentNeedle(const TCHAR* Failure)
{
	if (FCString::Strcmp(Failure, TEXT("IMPLICIT_NARROWING")) == 0)
	{
		return TEXT("RequireFailureEnum(SourceValue); // CONVERSION_CAUSE");
	}
	if (FCString::Strcmp(Failure, TEXT("NUMERIC_TO_ENUM")) == 0)
	{
		return TEXT("int SourceValue = 1;");
	}
	if (FCString::Strcmp(Failure, TEXT("UNRELATED_REFERENCE")) == 0)
	{
		return TEXT("RequireUnrelatedReference(SourceValue); // CONVERSION_CAUSE");
	}
	if (FCString::Strcmp(Failure, TEXT("BAD_DOWNCAST")) == 0)
	{
		return TEXT("RequireDerivedReference(SourceValue); // CONVERSION_CAUSE");
	}
	if (FCString::Strcmp(Failure, TEXT("NULL_VALUE_TARGET")) == 0)
	{
		return TEXT("return Target.Value; // CONVERSION_CAUSE");
	}
	if (FCString::Strcmp(Failure, TEXT("AMBIGUOUS_CONSTRUCTOR")) == 0)
	{
		return TEXT("SelectAmbiguousConstructor(int8(1)); // CONVERSION_CAUSE");
	}
	if (FCString::Strcmp(Failure, TEXT("AMBIGUOUS_OPERATOR")) == 0)
	{
		return TEXT("SourceValue + int8(1); // CONVERSION_CAUSE");
	}
	if (FCString::Strcmp(Failure, TEXT("EXPLICIT_ONLY_IMPLICIT_USE")) == 0)
	{
		return TEXT("int ConvertedValue = SourceValue; // CONVERSION_CAUSE");
	}
	if (FCString::Strcmp(Failure, TEXT("CONVERSION_EXCEPTION")) == 0)
	{
		return TEXT("FThrowingConversion SourceValue(9);");
	}
	if (FCString::Strcmp(Failure, TEXT("CONSTRUCTOR_EXCEPTION")) == 0)
	{
		return TEXT("FThrowingConversionConstructor SourceValue(9); // CONVERSION_CAUSE");
	}
	if (FCString::Strcmp(Failure, TEXT("ABI_MISMATCH")) == 0)
	{
		return TEXT("FConditionalConversionValue ConvertedValue = SourceValue; // CONVERSION_CAUSE");
	}
	return TEXT("bUseNumber ? 1 : FConditionalConversionValue(); // CONVERSION_CAUSE");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kFailures[] = {
		TEXT("IMPLICIT_NARROWING"), TEXT("NUMERIC_TO_ENUM"), TEXT("UNRELATED_REFERENCE"), TEXT("BAD_DOWNCAST"),
		TEXT("NULL_VALUE_TARGET"), TEXT("AMBIGUOUS_CONSTRUCTOR"), TEXT("AMBIGUOUS_OPERATOR"),
		TEXT("EXPLICIT_ONLY_IMPLICIT_USE"), TEXT("CONVERSION_EXCEPTION"), TEXT("CONSTRUCTOR_EXCEPTION"),
		TEXT("ABI_MISMATCH"), TEXT("CONDITIONAL_NO_COMMON_TYPE")};
	static const TCHAR* const kRecoveries[] = {TEXT("FRESH_MODULE"), TEXT("SAME_MODULE_OR_CONTEXT")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(24);
	for (int32 Index = 0; Index < 24; ++Index)
	{
		const TCHAR* const Failure = kFailures[Index / 2];
		const TCHAR* const Recovery = kRecoveries[Index % 2];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CONV-FAILURE-%s-%s"), Failure, Recovery);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Kind = IndependentKind(Failure);
		Cell.Exception = IndependentException(Failure);
		Cell.Needle = IndependentNeedle(Failure);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ConvFailureGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ConvFailureGenerator]")
{
	using namespace ConvFailureGeneratorTestHelpers;

	using AngelscriptTest::Generate::EConvFailureKind;
	using AngelscriptTest::Generate::EConvFailureRecovery;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FConvFailureGenerator;
	using AngelscriptTest::Generate::FConvFailureParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FConvFailureGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CONV-FAILURE")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangConvFailureAmbiguousConstructorFreshModule")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ConvFailureGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ConvFailureGenerator dump path=%s cases=24 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 10);
	REQUIRE(Cases.Num() == 24);
	CHECK(RejectIds.Num() == 14);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangConvFailureAmbiguousConstructorFreshModule()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangConvFailureImplicitNarrowingFreshModule()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ConvFailureGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 FaultCount = 0;
	int32 NormalCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		if (Expected.Kind == ECellKind::Reject)
		{
			++RejectCount;
			CHECK(Cases[Index].EntryDeclaration == FString());
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedException.IsEmpty());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK(RejectSource.Contains(TEXT("CONVERSION_CAUSE")));
			if (Representative.Contains(Expected.EntryName))
			{
				FString GeneratedBody;
				CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
		else if (Expected.Kind == ECellKind::Fault)
		{
			++FaultCount;
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedException == Expected.Exception);
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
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
		else
		{
			++NormalCount;
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == 1);
			CHECK(Generator.GetExpected(Expected.CaseId) == 1);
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
	CHECK(RejectCount == 14);
	CHECK(FaultCount == 6);
	CHECK(NormalCount == 4);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);

	FConvFailureParams DefaultParams;
	CHECK(Generator.BuildFailureSource(DefaultParams).IsEmpty());
	FConvFailureParams NormalParams;
	NormalParams.Failure = EConvFailureKind::AmbiguousConstructor;
	CHECK(Generator.BuildFailureSource(NormalParams).Contains(TEXT("int Entry()")));
	NormalParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildFailureSource(NormalParams).Contains(TEXT("int ProbeEntry()")));
	NormalParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildFailureSource(NormalParams).IsEmpty());
	NormalParams.FunctionName.Reset();
	NormalParams.Failure = static_cast<EConvFailureKind>(12);
	CHECK(Generator.BuildFailureSource(NormalParams).IsEmpty());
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
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CONV-FAILURE-")) == 24);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 14);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ConvFailureGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ConvFailureGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

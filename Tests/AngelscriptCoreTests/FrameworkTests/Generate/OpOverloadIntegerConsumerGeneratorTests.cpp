#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpOverloadIntegerConsumerGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	struct FExpectedCell
	{
		FString CaseId;
		FString EntryName;
		FString TypeNeedle;
		FString OperationNeedle;
		int32 Expected = 0;
		bool bReject = false;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-OVERLOAD-INTEGER-CONSUMER-UNARY_MEMBER-ASSIGNMENT");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-OP-NUMERIC-BINARY-INT-ADD-INT-ZERO");

	static const TCHAR* ScenarioToken(const int32 Index)
	{
		static const TCHAR* const kTokens[] = {
			TEXT("UNARY_MEMBER"), TEXT("UNARY_CONST_MEMBER"), TEXT("BINARY_INT_MEMBER"),
			TEXT("BINARY_INT_CONST_MEMBER"), TEXT("BINARY_INT64_PROMOTION"), TEXT("BINARY_VALUE_PARAMETER"),
			TEXT("INDEX_INT_PARAMETER"), TEXT("INDEX_INT64_PROMOTION"), TEXT("CALL_INT_MEMBER"),
			TEXT("CALL_INT64_PROMOTION"), TEXT("CONVERSION_INT_TARGET"), TEXT("BINARY_AMBIGUOUS_INT8"),
			TEXT("INDEX_AMBIGUOUS_INT8"), TEXT("CALL_AMBIGUOUS_INT8"), TEXT("CONVERSION_AMBIGUOUS_TARGET"),
			TEXT("UNARY_MISSING_COMPLEMENT"), TEXT("BINARY_MISSING_SUBTRACT"),
			TEXT("INDEX_MISSING_SECOND_ARGUMENT"), TEXT("CALL_MISSING_SECOND_ARGUMENT"),
			TEXT("CONVERSION_MISSING_TARGET")};
		return kTokens[Index];
	}

	static const TCHAR* ContextToken(const int32 Index)
	{
		static const TCHAR* const kTokens[] = {
			TEXT("ASSIGNMENT"), TEXT("RETURN"), TEXT("CONDITION"),
			TEXT("OVERLOAD_ARGUMENT"), TEXT("CHAIN"), TEXT("SWITCH_INDEX")};
		return kTokens[Index];
	}

	static int32 IndependentMarker(const int32 Scenario)
	{
		static const int32 kMarkers[] = {
			101, 102, 103, 104, 105, 106, 109, 110, 111, 112, 113,
			201, 203, 204, 205, 301, 302, 304, 305, 306};
		return kMarkers[Scenario];
	}

	static FString IndependentTypeNeedle(const int32 Scenario)
	{
		static const TCHAR* const kNames[] = {
			TEXT("FOverloadedIntegerUnaryMember"),
			TEXT("FOverloadedIntegerUnaryConstMember"),
			TEXT("FOverloadedIntegerBinaryIntMember"),
			TEXT("FOverloadedIntegerBinaryIntConstMember"),
			TEXT("FOverloadedIntegerBinaryInt64Promotion"),
			TEXT("FOverloadedIntegerBinaryValueParameter"),
			TEXT("FOverloadedIntegerIndexIntParameter"),
			TEXT("FOverloadedIntegerIndexInt64Promotion"),
			TEXT("FOverloadedIntegerCallIntMember"),
			TEXT("FOverloadedIntegerCallInt64Promotion"),
			TEXT("FOverloadedIntegerConversionIntTarget"),
			TEXT("FOverloadedIntegerBinaryAmbiguousInt8"),
			TEXT("FOverloadedIntegerIndexAmbiguousInt8"),
			TEXT("FOverloadedIntegerCallAmbiguousInt8"),
			TEXT("FOverloadedIntegerConversionAmbiguousTarget"),
			TEXT("FOverloadedIntegerUnaryMissingComplement"),
			TEXT("FOverloadedIntegerBinaryMissingSubtract"),
			TEXT("FOverloadedIntegerIndexMissingSecondArgument"),
			TEXT("FOverloadedIntegerCallMissingSecondArgument"),
			TEXT("FOverloadedIntegerConversionMissingTarget")};
		return kNames[Scenario];
	}

	static FString IndependentOperationNeedle(const int32 Scenario)
	{
		static const TCHAR* const kOps[] = {
			TEXT("-Left"), TEXT("-Left"), TEXT("Left + 6"), TEXT("Left + 6"),
			TEXT("Left + int8(6)"), TEXT("Left + Right"), TEXT("Left[6]"), TEXT("Left[int8(6)]"),
			TEXT("Left(6)"), TEXT("Left(int8(6))"), TEXT("int(Left)"), TEXT("Left + int8(6)"),
			TEXT("Left[int8(6)]"), TEXT("Left(int8(6))"), TEXT("ConsumeAmbiguous(Left)"),
			TEXT("~Left"), TEXT("Left - Right"), TEXT("Left[int8(1), int8(2)]"),
			TEXT("Left(1, 2)"), TEXT("ConsumeMissingConversion(Left)")};
		return kOps[Scenario];
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		TArray<FExpectedCell> Cells;
		Cells.SetNum(120);
		for (int32 Index = 0; Index < 120; ++Index)
		{
			const int32 Scenario = Index / 6;
			const int32 Context = Index % 6;
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-OVERLOAD-INTEGER-CONSUMER-%s-%s"),
				ScenarioToken(Scenario),
				ContextToken(Context));
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.TypeNeedle = IndependentTypeNeedle(Scenario);
			Cell.OperationNeedle = IndependentOperationNeedle(Scenario);
			Cell.bReject = Scenario >= 11;
			Cell.Expected = Cell.bReject ? 0 : IndependentMarker(Scenario);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpOverloadIntegerConsumerGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpOverloadIntegerConsumerGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpOverloadIntegerConsumerScenario;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpOverloadIntegerConsumerGenerator;
	using AngelscriptTest::Generate::FOpOverloadIntegerConsumerParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpOverloadIntegerConsumerGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-OVERLOAD-INTEGER-CONSUMER"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpOverloadIntegerConsumerUnaryMemberAssignment"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpOverloadIntegerConsumerGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpOverloadIntegerConsumerGenerator dump path=%s cases=120 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (66));
	REQUIRE((Cases.Num()) == (120));
	REQUIRE((RejectIds.Num()) == (54));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpOverloadIntegerConsumerGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.TypeNeedle));
		CHECK(GeneratedBody.Contains(Expected.OperationNeedle));
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString()));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(RejectIds.Contains(Expected.CaseId));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Cases[Index].bLimitedObservation);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}
	CHECK((RejectCount) == (54));
	CHECK((CountOccurrences(Aggregate, TEXT("int ReturnIntMarker"))) == (1));

	FOpOverloadIntegerConsumerParams DefaultParams;
	CHECK(Generator.BuildScenarioSource(DefaultParams).Contains(TEXT("int Entry()")));
	FOpOverloadIntegerConsumerParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildScenarioSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildScenarioSource(ProbeParams).IsEmpty());
	FOpOverloadIntegerConsumerParams RejectParams = DefaultParams;
	RejectParams.Scenario = EOpOverloadIntegerConsumerScenario::BinaryAmbiguousInt8;
	CHECK(Generator.BuildScenarioSource(RejectParams).IsEmpty());
	RejectParams.Scenario = static_cast<EOpOverloadIntegerConsumerScenario>(20);
	CHECK(Generator.BuildScenarioSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-OVERLOAD-INTEGER-CONSUMER-"))) == (120));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (54));
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		if (!Expected.bReject)
		{
			FString AggregateBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
			CHECK((DumpBody) == (AggregateBody));
		}
	}
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpOverloadIntegerConsumerGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpOverloadIntegerConsumerGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

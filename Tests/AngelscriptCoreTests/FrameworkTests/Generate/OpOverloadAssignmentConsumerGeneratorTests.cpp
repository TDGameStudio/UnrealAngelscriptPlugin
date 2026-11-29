#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpOverloadAssignmentConsumerGenerator.h"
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
		TEXT("LANG-OP-OVERLOAD-ASSIGNMENT-CONSUMER-ASSIGNMENT_INT_PARAMETER-ASSIGNMENT");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-OP-NUMERIC-BINARY-INT-ADD-INT-ZERO");

	static const TCHAR* ScenarioToken(const int32 Index)
	{
		static const TCHAR* const kTokens[] = {
			TEXT("ASSIGNMENT_INT_PARAMETER"),
			TEXT("ASSIGNMENT_VALUE_PARAMETER"),
			TEXT("ASSIGNMENT_AMBIGUOUS_INT8"),
			TEXT("ASSIGNMENT_MISSING_ADD_ASSIGN")};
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
		static const int32 kMarkers[] = {114, 115, 206, 307};
		return kMarkers[Scenario];
	}

	static FString IndependentTypeNeedle(const int32 Scenario)
	{
		static const TCHAR* const kNames[] = {
			TEXT("FOverloadedAssignmentIntParameter"),
			TEXT("FOverloadedAssignmentValueParameter"),
			TEXT("FOverloadedAssignmentAmbiguousInt8"),
			TEXT("FOverloadedAssignmentMissingAddAssign")};
		return kNames[Scenario];
	}

	static FString IndependentOperationNeedle(const int32 Scenario)
	{
		if (Scenario == 0)
		{
			return TEXT("Left = 6");
		}
		if (Scenario == 1)
		{
			return TEXT("Left = Right");
		}
		if (Scenario == 2)
		{
			return TEXT("Left = int8(6)");
		}
		return TEXT("Left += Right");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		TArray<FExpectedCell> Cells;
		Cells.SetNum(24);
		for (int32 Index = 0; Index < 24; ++Index)
		{
			const int32 Scenario = Index / 6;
			const int32 Context = Index % 6;
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-OVERLOAD-ASSIGNMENT-CONSUMER-%s-%s"),
				ScenarioToken(Scenario),
				ContextToken(Context));
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.TypeNeedle = IndependentTypeNeedle(Scenario);
			Cell.OperationNeedle = IndependentOperationNeedle(Scenario);
			Cell.bReject = Scenario >= 2;
			Cell.Expected = Cell.bReject ? 0 : IndependentMarker(Scenario);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpOverloadAssignmentConsumerGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpOverloadAssignmentConsumerGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpOverloadAssignmentConsumerScenario;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpOverloadAssignmentConsumerGenerator;
	using AngelscriptTest::Generate::FOpOverloadAssignmentConsumerParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpOverloadAssignmentConsumerGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-OVERLOAD-ASSIGNMENT-CONSUMER"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpOverloadAssignmentConsumerAssignmentIntParameterAssignment"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpOverloadAssignmentConsumerGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpOverloadAssignmentConsumerGenerator dump path=%s cases=24 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (12));
	REQUIRE((Cases.Num()) == (24));
	REQUIRE((RejectIds.Num()) == (12));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpOverloadAssignmentConsumerGenerator/RepresentativeSources.as"));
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
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (CaseSource));
			CHECK(CaseSource.Contains(TEXT("OP_OVERLOAD_OPERATION_CAUSE")));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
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
	CHECK((RejectCount) == (12));
	CHECK_FALSE(Aggregate.Contains(TEXT("OP_OVERLOAD_OPERATION_CAUSE")));
	CHECK((CountOccurrences(Aggregate, TEXT("struct FOverloadedAssignmentIntParameter"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("struct FOverloadedAssignmentValueParameter"))) == (1));

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (OwnedCase));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangOpOverloadAssignmentConsumerAssignmentIntParameterAssignment()")));

	FOpOverloadAssignmentConsumerParams DefaultParams;
	CHECK(Generator.BuildScenarioSource(DefaultParams).Contains(TEXT("int Entry()")));
	FOpOverloadAssignmentConsumerParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildScenarioSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildScenarioSource(ProbeParams).IsEmpty());
	FOpOverloadAssignmentConsumerParams RejectParams = DefaultParams;
	RejectParams.Scenario = EOpOverloadAssignmentConsumerScenario::AssignmentAmbiguousInt8;
	CHECK(Generator.BuildScenarioSource(RejectParams).IsEmpty());
	RejectParams.Scenario = static_cast<EOpOverloadAssignmentConsumerScenario>(4);
	CHECK(Generator.BuildScenarioSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-OVERLOAD-ASSIGNMENT-CONSUMER-"))) == (24));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (12));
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
		TEXT("C:/no-such-root/OpOverloadAssignmentConsumerGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpOverloadAssignmentConsumerGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

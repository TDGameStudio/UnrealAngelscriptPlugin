#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpResultContextGenerator.h"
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
		FString FamilyNeedle;
		int32 Expected = 0;
		bool bReject = false;
		bool bAmbiguous = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-OP-RESULT-CONTEXT-UNARY-ASSIGNMENT-EXACT");

	static const TCHAR* FamilyNeedle(const int32 Family)
	{
		switch (Family)
		{
		case 0:
			return TEXT("-TraceInt(EvaluationCount, 5)");
		case 1:
			return TEXT("TraceInt(EvaluationCount, 2) + TraceInt(EvaluationCount, 3)");
		case 2:
			return TEXT("TraceFloat(EvaluationCount, 2.0f) ** TraceFloat(EvaluationCount, 3.0f)");
		case 3:
			return TEXT("TraceInt(EvaluationCount, 6) & TraceInt(EvaluationCount, 3)");
		case 4:
			return TEXT("TraceInt(EvaluationCount, 1) << TraceInt(EvaluationCount, 3)");
		case 5:
			return TEXT("TraceInt(EvaluationCount, 3) < TraceInt(EvaluationCount, 4)");
		case 6:
			return TEXT("TraceBool(EvaluationCount, true) && TraceBool(EvaluationCount, true)");
		case 7:
			return TEXT("Assigned = TraceInt(EvaluationCount, 5)");
		case 8:
			return TEXT("++Incremented");
		default:
			return TEXT("FContextValue(TraceInt(EvaluationCount, 2)) + FContextValue(TraceInt(EvaluationCount, 3))");
		}
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kFamilies[] = {
			TEXT("UNARY"), TEXT("ARITHMETIC"), TEXT("POWER"), TEXT("BITWISE"), TEXT("SHIFT"),
			TEXT("COMPARISON"), TEXT("LOGICAL"), TEXT("ASSIGNMENT"), TEXT("INCREMENT"), TEXT("OVERLOADED")};
		static const TCHAR* const kContexts[] = {
			TEXT("ASSIGNMENT"), TEXT("RETURN"), TEXT("CONDITION"), TEXT("OVERLOAD_ARGUMENT"),
			TEXT("CHAIN"), TEXT("SWITCH_OR_INDEX")};
		static const TCHAR* const kOutcomes[] = {
			TEXT("EXACT"), TEXT("CONVERTED"), TEXT("AMBIGUOUS"), TEXT("REJECTED")};
		TArray<FExpectedCell> Cells;
		Cells.SetNum(240);
		for (int32 Index = 0; Index < 240; ++Index)
		{
			const int32 Family = Index / 24;
			const int32 Context = (Index / 4) % 6;
			const int32 Outcome = Index % 4;
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-RESULT-CONTEXT-%s-%s-%s"),
				kFamilies[Family],
				kContexts[Context],
				kOutcomes[Outcome]);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.FamilyNeedle = FamilyNeedle(Family);
			Cell.bReject = Outcome == 3;
			Cell.bAmbiguous = Outcome == 2;
			Cell.Expected = (Cell.bReject || Cell.bAmbiguous) ? 0 : 1;
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpResultContextGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpResultContextGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpResultContextContext;
	using AngelscriptTest::Generate::EOpResultContextFamily;
	using AngelscriptTest::Generate::EOpResultContextOutcome;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpResultContextGenerator;
	using AngelscriptTest::Generate::FOpResultContextParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpResultContextGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-RESULT-CONTEXT"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpResultContextUnaryAssignmentExact"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpResultContextGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpResultContextGenerator dump path=%s cases=240 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (180));
	REQUIRE((Cases.Num()) == (240));
	REQUIRE((RejectIds.Num()) == (60));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpResultContextGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString()));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.FamilyNeedle));
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
		}
		else if (Expected.bAmbiguous)
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
			CHECK(CaseSource.Contains(TEXT("SelectAmbiguous")));
			CHECK(CaseSource.Contains(Expected.FamilyNeedle));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (1));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (1));
			const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
			CHECK(CaseSource.Contains(Expected.FamilyNeedle));
		}
		if (Representative.Contains(Expected.EntryName))
		{
			const FString CaseSource = Expected.bReject
				? Generator.BuildRejectSource(Expected.CaseId)
				: Generator.BuildCaseSource(Expected.CaseId);
			FString GeneratedBody;
			CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}
	CHECK((RejectCount) == (60));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK((CountOccurrences(Aggregate, TEXT("struct FContextValue"))) == (1));

	FOpResultContextParams DefaultParams;
	CHECK(Generator.BuildSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildSource(DefaultParams).IsEmpty());
	FOpResultContextParams InvalidEnum;
	InvalidEnum.Family = static_cast<EOpResultContextFamily>(10);
	CHECK(Generator.BuildSource(InvalidEnum).IsEmpty());
	FOpResultContextParams RejectParams;
	RejectParams.Outcome = EOpResultContextOutcome::Rejected;
	CHECK(Generator.BuildSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-RESULT-CONTEXT-"))) == (240));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (60));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpResultContextGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpResultContextGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

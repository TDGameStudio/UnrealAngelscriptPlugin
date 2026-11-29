#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestVarCountedReferenceAssignmentGenerator.h"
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
		FString Needle;
		int32 Expected = 0;
		bool bFault = false;
		bool bSaveLoad = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-VAR-COUNTED-REFERENCE-ASSIGNMENT-FACTORY_LOCAL");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static int32 IndependentExpected(const TCHAR* Scenario)
	{
		if (FCString::Strcmp(Scenario, TEXT("FACTORY_LOCAL")) == 0
			|| FCString::Strcmp(Scenario, TEXT("SAVE_LOAD")) == 0)
		{
			return 410;
		}
		if (FCString::Strcmp(Scenario, TEXT("OVERWRITE")) == 0)
		{
			return 421;
		}
		if (FCString::Strcmp(Scenario, TEXT("NULL_ASSIGNMENT")) == 0)
		{
			return 1;
		}
		if (FCString::Strcmp(Scenario, TEXT("PARAMETER_RETURN")) == 0
			|| FCString::Strcmp(Scenario, TEXT("PARAMETER_RETURN_SAVE_LOAD")) == 0)
		{
			return 440;
		}
		return 0;
	}

	static FString IndependentNeedle(const TCHAR* Scenario)
	{
		if (FCString::Strcmp(Scenario, TEXT("FACTORY_LOCAL")) == 0
			|| FCString::Strcmp(Scenario, TEXT("SAVE_LOAD")) == 0)
		{
			return TEXT("CreateNativeCaseReference(410)");
		}
		if (FCString::Strcmp(Scenario, TEXT("OVERWRITE")) == 0)
		{
			return TEXT("CreateNativeCaseReference(421)");
		}
		if (FCString::Strcmp(Scenario, TEXT("NULL_ASSIGNMENT")) == 0)
		{
			return TEXT("Value = nullptr;");
		}
		if (FCString::Strcmp(Scenario, TEXT("PARAMETER_RETURN")) == 0
			|| FCString::Strcmp(Scenario, TEXT("PARAMETER_RETURN_SAVE_LOAD")) == 0)
		{
			return TEXT("PassCountedReference(Value)");
		}
		return TEXT("RaiseCountedReferenceException()");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kScenarios[] = {
			TEXT("FACTORY_LOCAL"), TEXT("OVERWRITE"), TEXT("NULL_ASSIGNMENT"), TEXT("PARAMETER_RETURN"),
			TEXT("EXCEPTION_FRAME"), TEXT("SAVE_LOAD"), TEXT("PARAMETER_RETURN_SAVE_LOAD")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(7);
		for (int32 Index = 0; Index < 7; ++Index)
		{
			const TCHAR* const Scenario = kScenarios[Index];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-VAR-COUNTED-REFERENCE-ASSIGNMENT-%s"), Scenario);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Needle = IndependentNeedle(Scenario);
			Cell.bFault = FCString::Strcmp(Scenario, TEXT("EXCEPTION_FRAME")) == 0;
			Cell.bSaveLoad = FCString::Strcmp(Scenario, TEXT("SAVE_LOAD")) == 0
				|| FCString::Strcmp(Scenario, TEXT("PARAMETER_RETURN_SAVE_LOAD")) == 0;
			Cell.Expected = Cell.bFault ? 0 : IndependentExpected(Scenario);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.VarCountedReferenceAssignmentGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][VarCountedReferenceAssignmentGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EVarReferenceAssignmentScenario;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FVarCountedReferenceAssignmentGenerator;
	using AngelscriptTest::Generate::FVarCountedReferenceAssignmentParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FVarCountedReferenceAssignmentGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-VAR-COUNTED-REFERENCE-ASSIGNMENT"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangVarCountedReferenceAssignmentFactoryLocal"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("VarCountedReferenceAssignmentGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(
		LogTemp,
		Display,
		TEXT("VarCountedReferenceAssignmentGenerator dump path=%s cases=7 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (7));
	REQUIRE((Cases.Num()) == (7));
	REQUIRE((ExpectedCells.Num()) == (7));
	CHECK((RepeatAggregate) == (Aggregate));

	int32 FaultCount = 0;
	int32 SaveLoadCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			CHECK((Cases[Index].ExpectedException) == (FString(TEXT("Divide by zero"))));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
		}
		else if (Expected.bSaveLoad)
		{
			++SaveLoadCount;
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK(Cases[Index].bLimitedObservation);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		}
		else
		{
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Cases[Index].ExpectedException.IsEmpty());
		}
	}
	CHECK((FaultCount) == (1));
	CHECK((SaveLoadCount) == (2));

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK((OwnedAgain) == (OwnedCase));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangVarCountedReferenceAssignmentFactoryLocal()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangVarCountedReferenceAssignmentFactoryLocal()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));
	CHECK((CountOccurrences(Aggregate, TEXT("class FNativeCaseReference\n"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("FNativeCaseReference CreateNativeCaseReference("))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("int RaiseCountedReferenceException()"))) == (1));

	FVarCountedReferenceAssignmentParams DefaultParams;
	const FString DefaultSingle = Generator.BuildReferenceAssignmentSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FVarCountedReferenceAssignmentParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildReferenceAssignmentSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/VarCountedReferenceAssignmentGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FVarCountedReferenceAssignmentParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildReferenceAssignmentSource(InvalidName).IsEmpty());
	FVarCountedReferenceAssignmentParams InvalidEnum = DefaultParams;
	InvalidEnum.Scenario = static_cast<EVarReferenceAssignmentScenario>(7);
	CHECK(Generator.BuildReferenceAssignmentSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Expected));

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/VarCountedReferenceAssignmentGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\VarCountedReferenceAssignmentGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-VAR-COUNTED-REFERENCE-ASSIGNMENT-"))) == (7));
	CHECK((CountOccurrences(Dump, TEXT("// Outcome: RuntimeException"))) == (1));
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		FString AggregateBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
		CHECK((DumpBody) == (AggregateBody));
	}
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/VarCountedReferenceAssignmentGenerator.as"),
		Dump,
		ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("VarCountedReferenceAssignmentGenerator.as")),
		Dump,
		FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

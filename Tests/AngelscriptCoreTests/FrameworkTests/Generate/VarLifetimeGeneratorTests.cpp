#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestVarLifetimeGenerator.h"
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
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-VAR-LIFETIME-BLOCK_END-ONE-LOCAL_VALUE");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static int32 IndependentExpected(const TCHAR* Exit)
	{
		if (FCString::Strcmp(Exit, TEXT("BLOCK_END")) == 0)
		{
			return 71;
		}
		if (FCString::Strcmp(Exit, TEXT("RETURN")) == 0)
		{
			return 72;
		}
		if (FCString::Strcmp(Exit, TEXT("BREAK")) == 0)
		{
			return 73;
		}
		if (FCString::Strcmp(Exit, TEXT("CONTINUE")) == 0)
		{
			return 74;
		}
		return 0;
	}

	static FString IndependentNeedle(const TCHAR* Exit, const TCHAR* Nesting, const TCHAR* Owner)
	{
		if (FCString::Strcmp(Nesting, TEXT("NESTED_CALL")) == 0)
		{
			return TEXT("NestedEntryLangVarLifetime");
		}
		if (FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0)
		{
			return TEXT("RaiseVariableLifetimeException");
		}
		if (FCString::Strcmp(Nesting, TEXT("LOOP")) == 0)
		{
			return TEXT("OwnerIteration");
		}
		if (FCString::Strcmp(Exit, TEXT("BREAK")) == 0)
		{
			return TEXT("break;");
		}
		if (FCString::Strcmp(Exit, TEXT("CONTINUE")) == 0)
		{
			return TEXT("continue;");
		}
		if (FCString::Strcmp(Exit, TEXT("RETURN")) == 0)
		{
			return TEXT("return 72 + Trace - Trace;");
		}
		if (FCString::Strcmp(Owner, TEXT("FIELD")) == 0)
		{
			return TEXT("FFieldLifetimeOwner");
		}
		if (FCString::Strcmp(Owner, TEXT("REFERENCE")) == 0)
		{
			return TEXT("CreateNativeCaseReference");
		}
		if (FCString::Strcmp(Owner, TEXT("NESTED_VALUE")) == 0)
		{
			return TEXT("FNestedLifetimeValue");
		}
		return TEXT("local_valueOwner0");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kExits[] = {
			TEXT("BLOCK_END"), TEXT("RETURN"), TEXT("BREAK"), TEXT("CONTINUE"), TEXT("EXCEPTION")};
		static const TCHAR* const kNestings[] = {
			TEXT("ONE"), TEXT("SEQUENTIAL"), TEXT("NESTED_SCOPES"), TEXT("LOOP"), TEXT("NESTED_CALL")};
		static const TCHAR* const kOwners[] = {
			TEXT("LOCAL_VALUE"), TEXT("NESTED_VALUE"), TEXT("FIELD"), TEXT("REFERENCE")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(100);
		for (int32 Index = 0; Index < 100; ++Index)
		{
			const TCHAR* const Exit = kExits[Index / 20];
			const TCHAR* const Nesting = kNestings[(Index / 4) % 5];
			const TCHAR* const Owner = kOwners[Index % 4];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-VAR-LIFETIME-%s-%s-%s"), Exit, Nesting, Owner);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bFault = FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0;
			Cell.Expected = Cell.bFault ? 0 : IndependentExpected(Exit);
			Cell.Needle = IndependentNeedle(Exit, Nesting, Owner);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.VarLifetimeGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][VarLifetimeGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EVarLifetimeExit;
	using AngelscriptTest::Generate::EVarLifetimeNesting;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FVarLifetimeGenerator;
	using AngelscriptTest::Generate::FVarLifetimeParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FVarLifetimeGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-VAR-LIFETIME"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangVarLifetimeBlockEndOneLocalValue"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("VarLifetimeGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(
		LogTemp,
		Display,
		TEXT("VarLifetimeGenerator dump path=%s cases=100 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (100));
	REQUIRE((Cases.Num()) == (100));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/VarLifetimeGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 FaultCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK((Cases[Index].ExpectedException) == (FString(TEXT("Divide by zero"))));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
		}
		else
		{
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		}
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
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
	CHECK((FaultCount) == (20));
	CHECK((CountOccurrences(Aggregate, TEXT("int RaiseVariableLifetimeException()"))) == (1));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FVarLifetimeParams DefaultParams;
	CHECK(Generator.BuildVariableLifetimeSource(DefaultParams).Contains(TEXT("int Entry()")));
	FVarLifetimeParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildVariableLifetimeSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildVariableLifetimeSource(ProbeParams).IsEmpty());
	FVarLifetimeParams InvalidEnum = DefaultParams;
	InvalidEnum.Exit = static_cast<EVarLifetimeExit>(5);
	CHECK(Generator.BuildVariableLifetimeSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (71));

	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-VAR-LIFETIME-"))) == (100));
	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/VarLifetimeGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\VarLifetimeGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/VarLifetimeGenerator.as"),
		Dump,
		ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("VarLifetimeGenerator.as")),
		Dump,
		FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

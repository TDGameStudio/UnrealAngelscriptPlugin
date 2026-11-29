#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestVarLoopDeclLifetimeGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-VAR-LOOP-DECL-LIFETIME-NORMAL-ZERO-FOR_INITIALIZER-SCRIPT_VALUE");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static int32 IndependentCount(const TCHAR* Iteration)
	{
		if (FCString::Strcmp(Iteration, TEXT("ONE")) == 0)
		{
			return 1;
		}
		if (FCString::Strcmp(Iteration, TEXT("THREE")) == 0)
		{
			return 3;
		}
		if (FCString::Strcmp(Iteration, TEXT("EIGHT")) == 0)
		{
			return 8;
		}
		return 0;
	}

	static int32 IndependentReturnBase(const TCHAR* Exit)
	{
		if (FCString::Strcmp(Exit, TEXT("NORMAL")) == 0)
		{
			return 7000;
		}
		if (FCString::Strcmp(Exit, TEXT("BREAK")) == 0)
		{
			return 7100;
		}
		if (FCString::Strcmp(Exit, TEXT("CONTINUE")) == 0)
		{
			return 7200;
		}
		if (FCString::Strcmp(Exit, TEXT("RETURN")) == 0)
		{
			return 7300;
		}
		return 7400;
	}

	static int32 IndependentBodyCount(const TCHAR* Exit, const TCHAR* Iteration, const TCHAR* Placement)
	{
		const int32 Count = IndependentCount(Iteration);
		const int32 FullCount = FCString::Strcmp(Placement, TEXT("DO_BODY")) == 0 && Count < 1 ? 1 : Count;
		if (FullCount > 0
			&& (FCString::Strcmp(Exit, TEXT("BREAK")) == 0
				|| FCString::Strcmp(Exit, TEXT("RETURN")) == 0
				|| FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0))
		{
			return 1;
		}
		return FullCount;
	}

	static FString IndependentNeedle(const TCHAR* Exit, const TCHAR* Placement, const TCHAR* Type)
	{
		if (FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0)
		{
			return TEXT("RaiseVariableLoopException");
		}
		if (FCString::Strcmp(Placement, TEXT("WHILE_BODY")) == 0)
		{
			return TEXT("while (Index < Limit)");
		}
		if (FCString::Strcmp(Placement, TEXT("DO_BODY")) == 0)
		{
			return TEXT("\tdo");
		}
		if (FCString::Strcmp(Placement, TEXT("FOR_INITIALIZER")) == 0)
		{
			return FCString::Strcmp(Type, TEXT("SCRIPT_VALUE")) == 0
				? TEXT("for (FScriptLoopValue Owner(100);")
				: TEXT("for (FNativeCaseValue Owner(100);");
		}
		if (FCString::Strcmp(Placement, TEXT("NESTED_BODY")) == 0)
		{
			return TEXT("++BodyCount;");
		}
		if (FCString::Strcmp(Exit, TEXT("BREAK")) == 0)
		{
			return TEXT("break;");
		}
		if (FCString::Strcmp(Exit, TEXT("RETURN")) == 0)
		{
			return TEXT("return 7300 + BodyCount;");
		}
		return TEXT("AdvanceVariableLoop");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kExits[] = {
			TEXT("NORMAL"), TEXT("BREAK"), TEXT("CONTINUE"), TEXT("RETURN"), TEXT("EXCEPTION")};
		static const TCHAR* const kIterations[] = {TEXT("ZERO"), TEXT("ONE"), TEXT("THREE"), TEXT("EIGHT")};
		static const TCHAR* const kPlacements[] = {
			TEXT("FOR_INITIALIZER"), TEXT("FOR_BODY"), TEXT("WHILE_BODY"), TEXT("DO_BODY"), TEXT("NESTED_BODY")};
		static const TCHAR* const kTypes[] = {TEXT("SCRIPT_VALUE"), TEXT("NATIVE_VALUE")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(200);
		for (int32 Index = 0; Index < 200; ++Index)
		{
			const TCHAR* const Exit = kExits[Index / 40];
			const TCHAR* const Iteration = kIterations[(Index / 10) % 4];
			const TCHAR* const Placement = kPlacements[(Index / 2) % 5];
			const TCHAR* const Type = kTypes[Index % 2];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-VAR-LOOP-DECL-LIFETIME-%s-%s-%s-%s"),
				Exit,
				Iteration,
				Placement,
				Type);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			const int32 BodyCount = IndependentBodyCount(Exit, Iteration, Placement);
			Cell.bFault = FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0 && BodyCount > 0;
			Cell.Expected = Cell.bFault ? 0 : IndependentReturnBase(Exit) + BodyCount;
			Cell.Needle = IndependentNeedle(Exit, Placement, Type);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.VarLoopDeclLifetimeGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][VarLoopDeclLifetimeGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EVarLoopExit;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FVarLoopDeclLifetimeGenerator;
	using AngelscriptTest::Generate::FVarLoopDeclLifetimeParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FVarLoopDeclLifetimeGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-VAR-LOOP-DECL-LIFETIME"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangVarLoopDeclLifetimeNormalZeroForInitializerScriptValue"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("VarLoopDeclLifetimeGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(
		LogTemp,
		Display,
		TEXT("VarLoopDeclLifetimeGenerator dump path=%s cases=200 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (200));
	REQUIRE((Cases.Num()) == (200));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/VarLoopDeclLifetimeGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 FaultCount = 0;
	int32 ExceptionZeroNonDo = 0;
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
			if (Expected.Expected == 7400)
			{
				++ExceptionZeroNonDo;
			}
		}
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
	CHECK((FaultCount) == (32));
	CHECK((ExceptionZeroNonDo) == (8));
	CHECK((CountOccurrences(Aggregate, TEXT("int RaiseVariableLoopException()"))) == (1));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FVarLoopDeclLifetimeParams DefaultParams;
	CHECK(Generator.BuildVariableLoopSource(DefaultParams).Contains(TEXT("int Entry()")));
	FVarLoopDeclLifetimeParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildVariableLoopSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildVariableLoopSource(ProbeParams).IsEmpty());
	FVarLoopDeclLifetimeParams InvalidEnum = DefaultParams;
	InvalidEnum.Exit = static_cast<EVarLoopExit>(5);
	CHECK(Generator.BuildVariableLoopSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (7000));

	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-VAR-LOOP-DECL-LIFETIME-"))) == (200));
	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/VarLoopDeclLifetimeGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\VarLoopDeclLifetimeGenerator.as"))));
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
		TEXT("C:/no-such-root/VarLoopDeclLifetimeGenerator.as"),
		Dump,
		ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("VarLoopDeclLifetimeGenerator.as")),
		Dump,
		FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

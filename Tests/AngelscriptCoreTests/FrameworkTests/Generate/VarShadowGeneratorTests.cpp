#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestVarShadowGenerator.h"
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
		bool bReject = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-VAR-SHADOW-NONE-FUNCTION_AFTER_DECLARATION");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentIsParam(const TCHAR* Relation)
	{
		return FCString::Strcmp(Relation, TEXT("PARAMETER_GLOBAL")) == 0
			|| FCString::Strcmp(Relation, TEXT("PARAMETER_MEMBER")) == 0;
	}

	static bool IndependentIsBefore(const TCHAR* Path)
	{
		return FCString::Strcmp(Path, TEXT("FUNCTION_BEFORE_DECLARATION")) == 0
			|| FCString::Strcmp(Path, TEXT("NESTED_BLOCK_BEFORE")) == 0
			|| FCString::Strcmp(Path, TEXT("IF_BRANCH_BEFORE")) == 0
			|| FCString::Strcmp(Path, TEXT("SWITCH_CASE_BEFORE")) == 0
			|| FCString::Strcmp(Path, TEXT("WHILE_BEFORE")) == 0
			|| FCString::Strcmp(Path, TEXT("NESTED_CALL_CALLER_BEFORE")) == 0;
	}

	static bool IndependentIsInner(const TCHAR* Path)
	{
		return FCString::Strcmp(Path, TEXT("NESTED_BLOCK_INSIDE")) == 0
			|| FCString::Strcmp(Path, TEXT("IF_BRANCH_INSIDE")) == 0
			|| FCString::Strcmp(Path, TEXT("SWITCH_CASE_INSIDE")) == 0
			|| FCString::Strcmp(Path, TEXT("FOR_INITIALIZER")) == 0
			|| FCString::Strcmp(Path, TEXT("FOR_BODY")) == 0
			|| FCString::Strcmp(Path, TEXT("WHILE_BODY")) == 0
			|| FCString::Strcmp(Path, TEXT("FUNCTION_SIBLING_CALL")) == 0
			|| FCString::Strcmp(Path, TEXT("NESTED_CALL_CALLEE")) == 0;
	}

	static bool IndependentReject(const TCHAR* Relation, const TCHAR* Path)
	{
		if (FCString::Strcmp(Path, TEXT("AFTER_OWNER")) == 0)
		{
			return !IndependentIsParam(Relation);
		}
		return IndependentIsBefore(Path) && !IndependentIsParam(Relation);
	}

	static int32 IndependentExpected(const TCHAR* Relation, const TCHAR* Path)
	{
		if (FCString::Strcmp(Path, TEXT("AFTER_OWNER")) == 0 && IndependentIsParam(Relation))
		{
			return 5;
		}
		if (IndependentIsParam(Relation))
		{
			return 11;
		}
		if (IndependentIsInner(Path))
		{
			if (FCString::Strcmp(Relation, TEXT("INNER_OUTER")) == 0)
			{
				return 22;
			}
			if (FCString::Strcmp(Relation, TEXT("SIBLING")) == 0)
			{
				return 21;
			}
		}
		return 11;
	}

	static FString IndependentPathSuffix(const TCHAR* Path)
	{
		return AngelscriptTest::Generate::MakeCanonicalEntryName(FString(Path)).Mid(5);
	}

	static FString IndependentNeedle(const TCHAR* Relation, const TCHAR* Path, const FString& EntryName)
	{
		if (FCString::Strcmp(Relation, TEXT("PARAMETER_MEMBER")) == 0)
		{
			if (FCString::Strcmp(Path, TEXT("AFTER_OWNER")) == 0)
			{
				return TEXT("Owner.ReadAfterOwner()");
			}
			return FString::Printf(TEXT("FScopeOwner%s Owner"), *IndependentPathSuffix(Path));
		}
		if (FCString::Strcmp(Path, TEXT("AFTER_OWNER")) == 0)
		{
			return TEXT("return ReadAfterOwner();");
		}
		if (FCString::Strcmp(Relation, TEXT("PARAMETER_GLOBAL")) == 0)
		{
			return FString::Printf(TEXT("return ScopeOwner%s(11);"), *EntryName);
		}
		return FString::Printf(TEXT("return ScopeOwner%s();"), *EntryName);
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kRelations[] = {
			TEXT("NONE"), TEXT("INNER_OUTER"), TEXT("PARAMETER_GLOBAL"), TEXT("PARAMETER_MEMBER"), TEXT("SIBLING")};
		static const TCHAR* const kPaths[] = {
			TEXT("FUNCTION_BEFORE_DECLARATION"), TEXT("FUNCTION_AFTER_DECLARATION"), TEXT("FUNCTION_SIBLING_CALL"),
			TEXT("NESTED_BLOCK_BEFORE"), TEXT("NESTED_BLOCK_INSIDE"), TEXT("NESTED_BLOCK_AFTER"),
			TEXT("IF_BRANCH_BEFORE"), TEXT("IF_BRANCH_INSIDE"), TEXT("IF_BRANCH_AFTER"),
			TEXT("SWITCH_CASE_BEFORE"), TEXT("SWITCH_CASE_INSIDE"), TEXT("SWITCH_CASE_AFTER"),
			TEXT("FOR_INITIALIZER"), TEXT("FOR_BODY"), TEXT("FOR_AFTER"),
			TEXT("WHILE_BEFORE"), TEXT("WHILE_BODY"), TEXT("WHILE_AFTER"),
			TEXT("NESTED_CALL_CALLER_BEFORE"), TEXT("NESTED_CALL_CALLEE"), TEXT("NESTED_CALL_CALLER_AFTER"),
			TEXT("AFTER_OWNER")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(110);
		for (int32 Index = 0; Index < 110; ++Index)
		{
			const TCHAR* const Relation = kRelations[Index / 22];
			const TCHAR* const Path = kPaths[Index % 22];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-VAR-SHADOW-%s-%s"), Relation, Path);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Relation, Path);
			Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Relation, Path);
			Cell.Needle = IndependentNeedle(Relation, Path, Cell.EntryName);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.VarShadowGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][VarShadowGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EVarShadowPath;
	using AngelscriptTest::Generate::EVarShadowRelation;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FVarShadowGenerator;
	using AngelscriptTest::Generate::FVarShadowParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FVarShadowGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-VAR-SHADOW"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangVarShadowNoneFunctionAfterDeclaration"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("VarShadowGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(
		LogTemp,
		Display,
		TEXT("VarShadowGenerator dump path=%s cases=110 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (89));
	REQUIRE((Cases.Num()) == (110));
	REQUIRE((RejectIds.Num()) == (21));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK_FALSE(Aggregate.Contains(TEXT("foreach")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/VarShadowGenerator/RepresentativeSources.as"));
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
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK((GeneratedBody) == (GoldBody));
			}
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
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
	}
	CHECK((RejectCount) == (21));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FVarShadowParams DefaultParams;
	CHECK(Generator.BuildScopeSource(DefaultParams).Contains(TEXT("int Entry()")));
	FVarShadowParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildScopeSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildScopeSource(ProbeParams).IsEmpty());
	FVarShadowParams InvalidEnum = DefaultParams;
	InvalidEnum.Relation = static_cast<EVarShadowRelation>(5);
	CHECK(Generator.BuildScopeSource(InvalidEnum).IsEmpty());
	FVarShadowParams RejectParams = DefaultParams;
	RejectParams.Path = EVarShadowPath::FunctionBeforeDeclaration;
	CHECK(Generator.BuildScopeSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[1].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[1].CaseId) == (ExpectedCells[1].CaseId));
	CHECK((Relisted[1].ExpectedReturn.Get(MIN_int32)) == (11));

	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-VAR-SHADOW-"))) == (110));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (21));
	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/VarShadowGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\VarShadowGenerator.as"))));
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
		TEXT("C:/no-such-root/VarShadowGenerator.as"),
		Dump,
		ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("VarShadowGenerator.as")),
		Dump,
		FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

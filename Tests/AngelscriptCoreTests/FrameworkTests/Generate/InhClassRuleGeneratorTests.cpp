#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestInhClassRuleGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-INH-CLASS-RULE-CONCRETE_INSTANTIATE-RUNTIME");

	static bool IndependentReject(const TCHAR* Scenario)
	{
		return FCString::Strcmp(Scenario, TEXT("CONCRETE_BASE_INHERIT")) != 0
			&& FCString::Strcmp(Scenario, TEXT("CONCRETE_INSTANTIATE")) != 0
			&& FCString::Strcmp(Scenario, TEXT("FINAL_METHOD_INHERIT")) != 0
			&& FCString::Strcmp(Scenario, TEXT("IMPLICIT_OVERRIDE_WITHOUT_KEYWORD")) != 0
			&& FCString::Strcmp(Scenario, TEXT("EXACT_OVERRIDE")) != 0
			&& FCString::Strcmp(Scenario, TEXT("DEEP_OVERRIDE")) != 0;
	}

	static int32 IndependentExpected(const TCHAR* Scenario)
	{
		if (FCString::Strcmp(Scenario, TEXT("CONCRETE_BASE_INHERIT")) == 0)
		{
			return 31;
		}
		if (FCString::Strcmp(Scenario, TEXT("CONCRETE_INSTANTIATE")) == 0)
		{
			return 41;
		}
		if (FCString::Strcmp(Scenario, TEXT("FINAL_METHOD_INHERIT")) == 0)
		{
			return 61;
		}
		if (FCString::Strcmp(Scenario, TEXT("IMPLICIT_OVERRIDE_WITHOUT_KEYWORD")) == 0)
		{
			return 122;
		}
		if (FCString::Strcmp(Scenario, TEXT("EXACT_OVERRIDE")) == 0)
		{
			return 132;
		}
		if (FCString::Strcmp(Scenario, TEXT("DEEP_OVERRIDE")) == 0)
		{
			return 163;
		}
		return 0;
	}

	static FString IndependentNeedle(const TCHAR* Scenario)
	{
		if (FCString::Strcmp(Scenario, TEXT("ABSTRACT_CLASS_KEYWORD_REJECTED")) == 0)
		{
			return TEXT("abstract class ");
		}
		if (FCString::Strcmp(Scenario, TEXT("FINAL_CLASS_KEYWORD_REJECTED")) == 0)
		{
			return TEXT("final class ");
		}
		if (FCString::Strcmp(Scenario, TEXT("CONCRETE_BASE_INHERIT")) == 0)
		{
			return TEXT("return 31;");
		}
		if (FCString::Strcmp(Scenario, TEXT("CONCRETE_INSTANTIATE")) == 0)
		{
			return TEXT("return 41;");
		}
		if (FCString::Strcmp(Scenario, TEXT("FINAL_METHOD_OVERRIDE")) == 0)
		{
			return TEXT("final");
		}
		if (FCString::Strcmp(Scenario, TEXT("FINAL_METHOD_INHERIT")) == 0)
		{
			return TEXT("return 61;");
		}
		if (FCString::Strcmp(Scenario, TEXT("INVALID_BASE_NAME")) == 0)
		{
			return TEXT("FMissingRuleBase");
		}
		if (FCString::Strcmp(Scenario, TEXT("INVALID_BASE_KIND")) == 0)
		{
			return TEXT("struct ");
		}
		if (FCString::Strcmp(Scenario, TEXT("DUPLICATE_BASE")) == 0)
		{
			return TEXT(", ");
		}
		if (FCString::Strcmp(Scenario, TEXT("INHERITANCE_CYCLE_DIRECT")) == 0)
		{
			return TEXT("return 101;");
		}
		if (FCString::Strcmp(Scenario, TEXT("INHERITANCE_CYCLE_INDIRECT")) == 0)
		{
			return TEXT("return 111;");
		}
		if (FCString::Strcmp(Scenario, TEXT("IMPLICIT_OVERRIDE_WITHOUT_KEYWORD")) == 0)
		{
			return TEXT("return 122;");
		}
		if (FCString::Strcmp(Scenario, TEXT("EXACT_OVERRIDE")) == 0)
		{
			return TEXT("return 132;");
		}
		if (FCString::Strcmp(Scenario, TEXT("OVERRIDE_WITHOUT_BASE")) == 0)
		{
			return TEXT("override");
		}
		if (FCString::Strcmp(Scenario, TEXT("RETURN_TYPE_MISMATCH")) == 0)
		{
			return TEXT("float Value() override");
		}
		return TEXT("return 163;");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kScenarios[] = {
			TEXT("ABSTRACT_CLASS_KEYWORD_REJECTED"), TEXT("FINAL_CLASS_KEYWORD_REJECTED"),
			TEXT("CONCRETE_BASE_INHERIT"), TEXT("CONCRETE_INSTANTIATE"), TEXT("FINAL_METHOD_OVERRIDE"),
			TEXT("FINAL_METHOD_INHERIT"), TEXT("INVALID_BASE_NAME"), TEXT("INVALID_BASE_KIND"),
			TEXT("DUPLICATE_BASE"), TEXT("INHERITANCE_CYCLE_DIRECT"), TEXT("INHERITANCE_CYCLE_INDIRECT"),
			TEXT("IMPLICIT_OVERRIDE_WITHOUT_KEYWORD"), TEXT("EXACT_OVERRIDE"), TEXT("OVERRIDE_WITHOUT_BASE"),
			TEXT("RETURN_TYPE_MISMATCH"), TEXT("DEEP_OVERRIDE")};
		static const TCHAR* const kObservations[] = {
			TEXT("COMPILE"), TEXT("DIAGNOSTIC"), TEXT("METADATA"), TEXT("RUNTIME")};
		TArray<FExpectedCell> Cells;
		Cells.SetNum(64);
		for (int32 Index = 0; Index < 64; ++Index)
		{
			const TCHAR* const Scenario = kScenarios[Index / 4];
			const TCHAR* const Observation = kObservations[Index % 4];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-INH-CLASS-RULE-%s-%s"), Scenario, Observation);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Scenario);
			Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Scenario);
			Cell.Needle = IndependentNeedle(Scenario);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.InhClassRuleGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][InhClassRuleGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EInhClassRuleObservation;
	using AngelscriptTest::Generate::EInhClassRuleScenario;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FInhClassRuleGenerator;
	using AngelscriptTest::Generate::FInhClassRuleParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FInhClassRuleGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-INH-CLASS-RULE"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangInhClassRuleConcreteInstantiateRuntime"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("InhClassRuleGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("InhClassRuleGenerator dump path=%s cases=64 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (24));
	REQUIRE((Cases.Num()) == (64));
	REQUIRE((RejectIds.Num()) == (40));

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
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
	}
	CHECK((RejectCount) == (40));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangInhClassRuleConcreteInstantiateRuntime()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("abstract class")));
	CHECK((CountOccurrences(Aggregate, TEXT("class FRulePrimary"))) == (24));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FInhClassRuleParams DefaultParams;
	DefaultParams.Scenario = EInhClassRuleScenario::ConcreteInstantiate;
	CHECK(Generator.BuildInheritanceRuleSource(DefaultParams).Contains(TEXT("int Entry()")));
	FInhClassRuleParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildInheritanceRuleSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildInheritanceRuleSource(ProbeParams).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/InhClassRuleGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
		CHECK(CaseSource.Contains(Expected.Needle));
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FInhClassRuleParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildInheritanceRuleSource(InvalidName).IsEmpty());
	FInhClassRuleParams InvalidEnum = DefaultParams;
	InvalidEnum.Scenario = static_cast<EInhClassRuleScenario>(16);
	CHECK(Generator.BuildInheritanceRuleSource(InvalidEnum).IsEmpty());
	FInhClassRuleParams RejectParams = DefaultParams;
	RejectParams.Scenario = EInhClassRuleScenario::AbstractClassKeywordRejected;
	CHECK(Generator.BuildInheritanceRuleSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-INH-ACCESS-DEFAULT-FIELD-OWNER")).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-INH-CLASS-RULE-"))) == (64));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (40));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/InhClassRuleGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("InhClassRuleGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

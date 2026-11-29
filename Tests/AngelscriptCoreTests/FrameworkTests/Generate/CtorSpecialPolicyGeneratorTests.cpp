#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestCtorSpecialPolicyGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace CtorSpecialPolicyGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
	bool bLimited = false;
};

static constexpr const TCHAR* ProbeCaseId =
	TEXT("LANG-CTOR-SPECIAL-POLICY-COMPILE-IMPLICIT_STRUCT_DEFAULT");
static constexpr const TCHAR* ZeroCaseId =
	TEXT("LANG-CTOR-SPECIAL-POLICY-COMPILE-IMPLICIT_STRUCT_DEFAULT");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static bool IndependentReject(const TCHAR* Scenario)
{
	return FCString::Strcmp(Scenario, TEXT("PARAMETER_SUPPRESSES_DEFAULT_OPTION_OFF")) == 0
		|| FCString::Strcmp(Scenario, TEXT("IMPLICIT_STRUCT_COPY")) == 0
		|| FCString::Strcmp(Scenario, TEXT("USER_DESTRUCTOR_COPY")) == 0
		|| FCString::Strcmp(Scenario, TEXT("MISSING_BASE_DEFAULT_OPTION_OFF")) == 0
		|| FCString::Strcmp(Scenario, TEXT("COPY_AFTER_USER_CONSTRUCTOR")) == 0;
}

static int32 IndependentExpected(const TCHAR* Scenario)
{
	if (FCString::Strcmp(Scenario, TEXT("DECLARED_STRUCT_DEFAULT")) == 0)
	{
		return 12;
	}
	if (FCString::Strcmp(Scenario, TEXT("PARAMETER_PRESERVES_GENERATED_DEFAULT")) == 0)
	{
		return 13;
	}
	if (FCString::Strcmp(Scenario, TEXT("DECLARED_STRUCT_COPY")) == 0)
	{
		return 32;
	}
	if (FCString::Strcmp(Scenario, TEXT("IMPLICIT_STRUCT_ASSIGNMENT")) == 0)
	{
		return 34;
	}
	if (FCString::Strcmp(Scenario, TEXT("DECLARED_STRUCT_ASSIGNMENT")) == 0)
	{
		return 36;
	}
	if (FCString::Strcmp(Scenario, TEXT("CLASS_FACTORY_DEFAULT")) == 0)
	{
		return 20;
	}
	if (FCString::Strcmp(Scenario, TEXT("CLASS_PARAMETER_FACTORY")) == 0)
	{
		return 21;
	}
	if (FCString::Strcmp(Scenario, TEXT("DERIVED_GENERATED_DEFAULT")) == 0)
	{
		return 34;
	}
	if (FCString::Strcmp(Scenario, TEXT("DERIVED_EXPLICIT_SUPER")) == 0)
	{
		return 26;
	}
	if (FCString::Strcmp(Scenario, TEXT("ASSIGNMENT_SELF_STABILITY")) == 0)
	{
		return 84;
	}
	return 0;
}

static FString IndependentNeedle(const TCHAR* Scenario)
{
	if (FCString::Strcmp(Scenario, TEXT("IMPLICIT_STRUCT_DEFAULT")) == 0)
	{
		return TEXT("RecordConstructorPolicyMarker(101)");
	}
	if (FCString::Strcmp(Scenario, TEXT("DECLARED_STRUCT_DEFAULT")) == 0)
	{
		return TEXT("Value = 12;");
	}
	if (FCString::Strcmp(Scenario, TEXT("PARAMETER_PRESERVES_GENERATED_DEFAULT")) == 0)
	{
		return TEXT("ParameterValue(13)");
	}
	if (FCString::Strcmp(Scenario, TEXT("PARAMETER_SUPPRESSES_DEFAULT_OPTION_OFF")) == 0)
	{
		return TEXT("FPolicyValuePARAMETERSUPPRESSESDEFAULTOPTIONOFF Value;");
	}
	if (FCString::Strcmp(Scenario, TEXT("IMPLICIT_STRUCT_COPY")) == 0)
	{
		return TEXT("Target(Source)");
	}
	if (FCString::Strcmp(Scenario, TEXT("DECLARED_STRUCT_COPY")) == 0)
	{
		return TEXT("Source.Value = 16;");
	}
	if (FCString::Strcmp(Scenario, TEXT("IMPLICIT_STRUCT_ASSIGNMENT")) == 0)
	{
		return TEXT("Source.Value = 17;");
	}
	if (FCString::Strcmp(Scenario, TEXT("DECLARED_STRUCT_ASSIGNMENT")) == 0)
	{
		return TEXT("Source.Value = 18;");
	}
	if (FCString::Strcmp(Scenario, TEXT("USER_DESTRUCTOR_COPY")) == 0)
	{
		return TEXT("~FPolicyValueUSERDESTRUCTORCOPY()");
	}
	if (FCString::Strcmp(Scenario, TEXT("CLASS_FACTORY_DEFAULT")) == 0)
	{
		return TEXT("FPolicyClassCLASSFACTORYDEFAULT()");
	}
	if (FCString::Strcmp(Scenario, TEXT("CLASS_PARAMETER_FACTORY")) == 0)
	{
		return TEXT("FPolicyClassCLASSPARAMETERFACTORY(21)");
	}
	if (FCString::Strcmp(Scenario, TEXT("DERIVED_GENERATED_DEFAULT")) == 0)
	{
		return TEXT("Value.BaseValue + Value.DerivedValue");
	}
	if (FCString::Strcmp(Scenario, TEXT("DERIVED_EXPLICIT_SUPER")) == 0)
	{
		return TEXT("super(13);");
	}
	if (FCString::Strcmp(Scenario, TEXT("MISSING_BASE_DEFAULT_OPTION_OFF")) == 0)
	{
		return TEXT("FPolicyBaseMISSINGBASEDEFAULTOPTIONOFF(int InValue)");
	}
	if (FCString::Strcmp(Scenario, TEXT("COPY_AFTER_USER_CONSTRUCTOR")) == 0)
	{
		return TEXT("FPolicyValueCOPYAFTERUSERCONSTRUCTOR Source(15)");
	}
	return TEXT("Value = Value;");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kObservations[] = {
		TEXT("COMPILE"), TEXT("METADATA"), TEXT("RUNTIME"), TEXT("LIFECYCLE")};
	static const TCHAR* const kScenarios[] = {
		TEXT("IMPLICIT_STRUCT_DEFAULT"),
		TEXT("DECLARED_STRUCT_DEFAULT"),
		TEXT("PARAMETER_PRESERVES_GENERATED_DEFAULT"),
		TEXT("PARAMETER_SUPPRESSES_DEFAULT_OPTION_OFF"),
		TEXT("IMPLICIT_STRUCT_COPY"),
		TEXT("DECLARED_STRUCT_COPY"),
		TEXT("IMPLICIT_STRUCT_ASSIGNMENT"),
		TEXT("DECLARED_STRUCT_ASSIGNMENT"),
		TEXT("USER_DESTRUCTOR_COPY"),
		TEXT("CLASS_FACTORY_DEFAULT"),
		TEXT("CLASS_PARAMETER_FACTORY"),
		TEXT("DERIVED_GENERATED_DEFAULT"),
		TEXT("DERIVED_EXPLICIT_SUPER"),
		TEXT("MISSING_BASE_DEFAULT_OPTION_OFF"),
		TEXT("COPY_AFTER_USER_CONSTRUCTOR"),
		TEXT("ASSIGNMENT_SELF_STABILITY"),
	};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(64);
	for (int32 Index = 0; Index < 64; ++Index)
	{
		const TCHAR* const Observation = kObservations[Index / 16];
		const TCHAR* const Scenario = kScenarios[Index % 16];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CTOR-SPECIAL-POLICY-%s-%s"), Observation, Scenario);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Scenario);
		Cell.bLimited = FCString::Strcmp(Observation, TEXT("RUNTIME")) != 0;
		Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Scenario);
		Cell.Needle = IndependentNeedle(Scenario);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.CtorSpecialPolicyGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][CtorSpecialPolicyGenerator]")
{
	using namespace CtorSpecialPolicyGeneratorTestHelpers;

	using AngelscriptTest::Generate::ECtorSpecialPolicyObservation;
	using AngelscriptTest::Generate::ECtorSpecialPolicyScenario;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FCtorSpecialPolicyGenerator;
	using AngelscriptTest::Generate::FCtorSpecialPolicyParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FCtorSpecialPolicyGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CTOR-SPECIAL-POLICY")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangCtorSpecialPolicyCompileImplicitStructDefault")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("CtorSpecialPolicyGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("CtorSpecialPolicyGenerator dump path=%s cases=64 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 44);
	REQUIRE(Cases.Num() == 64);
	CHECK(RejectIds.Num() == 20);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangCtorSpecialPolicyCompileImplicitStructDefault()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangCtorSpecialPolicyCompileImplicitStructCopy()")));
	CHECK(CountOccurrences(Aggregate, TEXT("void RecordConstructorPolicyMarker(int Marker)")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/CtorSpecialPolicyGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 ZeroCount = 0;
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
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Cases[Index].ExpectedException.IsEmpty());
			CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("constructor-policy")));
			CHECK(Cases[Index].bLimitedObservation == Expected.bLimited);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK((GeneratedBody.Contains(Expected.Needle) || Aggregate.Contains(Expected.Needle)));
			if (Expected.Expected == 0)
			{
				++ZeroCount;
			}
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 20);
	CHECK(ZeroCount == 4);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);

	FCtorSpecialPolicyParams DefaultParams;
	CHECK(Generator.BuildConstructorPolicySource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildConstructorPolicySource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildConstructorPolicySource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Scenario = ECtorSpecialPolicyScenario::ImplicitStructCopy;
	CHECK(Generator.BuildConstructorPolicySource(DefaultParams).IsEmpty());
	DefaultParams.Scenario = ECtorSpecialPolicyScenario::ImplicitStructDefault;
	DefaultParams.Observation = static_cast<ECtorSpecialPolicyObservation>(4);
	CHECK(Generator.BuildConstructorPolicySource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);
	CHECK(Generator.GetExpected(ZeroCaseId) == 0);
	bool bFoundZeroCase = false;
	for (const FGeneratedCaseInfo& Info : Cases)
	{
		if (Info.CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Info.ExpectedReturn.IsSet());
			CHECK(Info.ExpectedReturn.Get(MIN_int32) == 0);
		}
	}
	CHECK(bFoundZeroCase);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CTOR-SPECIAL-POLICY-")) == 64);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 20);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/CtorSpecialPolicyGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("CtorSpecialPolicyGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

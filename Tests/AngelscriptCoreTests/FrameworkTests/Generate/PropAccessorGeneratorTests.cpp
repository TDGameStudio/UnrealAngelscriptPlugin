#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestPropAccessorGenerator.h"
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
		bool bFault = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-PROP-ACCESSOR-GETTER_READ_MUTABLE-SINGLE_LINE");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentReject(const TCHAR* Scenario)
	{
		return FCString::Strcmp(Scenario, TEXT("GETTER_NONCONST_READ_CONST_REJECTED")) == 0
			|| FCString::Strcmp(Scenario, TEXT("GETTER_WRITE_MISSING")) == 0
			|| FCString::Strcmp(Scenario, TEXT("GETTER_COMPOUND_MISSING_SET")) == 0
			|| FCString::Strcmp(Scenario, TEXT("SETTER_WRITE_CONST_REJECTED")) == 0
			|| FCString::Strcmp(Scenario, TEXT("SETTER_READ_MISSING")) == 0
			|| FCString::Strcmp(Scenario, TEXT("SETTER_COMPOUND_MISSING_GET")) == 0
			|| FCString::Strcmp(Scenario, TEXT("BOTH_COMPOUND_CONST_REJECTED")) == 0;
	}

	static bool IndependentFault(const TCHAR* Scenario)
	{
		return FCString::Strcmp(Scenario, TEXT("THROWING_GETTER")) == 0
			|| FCString::Strcmp(Scenario, TEXT("THROWING_SETTER")) == 0;
	}

	static bool IndependentWrite(const TCHAR* Scenario)
	{
		return FCString::Strcmp(Scenario, TEXT("GETTER_WRITE_MISSING")) == 0
			|| FCString::Strcmp(Scenario, TEXT("SETTER_WRITE_MUTABLE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("SETTER_WRITE_CONST_REJECTED")) == 0
			|| FCString::Strcmp(Scenario, TEXT("BOTH_WRITE_MUTABLE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("RECURSIVE_SETTER")) == 0
			|| FCString::Strcmp(Scenario, TEXT("THROWING_SETTER")) == 0;
	}

	static bool IndependentCompound(const TCHAR* Scenario)
	{
		return FCString::Strcmp(Scenario, TEXT("GETTER_COMPOUND_MISSING_SET")) == 0
			|| FCString::Strcmp(Scenario, TEXT("SETTER_COMPOUND_MISSING_GET")) == 0
			|| FCString::Strcmp(Scenario, TEXT("BOTH_COMPOUND_MUTABLE")) == 0
			|| FCString::Strcmp(Scenario, TEXT("BOTH_COMPOUND_CONST_REJECTED")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Scenario)
	{
		if (IndependentReject(Scenario) || IndependentFault(Scenario))
		{
			return 0;
		}
		if (FCString::Strcmp(Scenario, TEXT("BOTH_COMPOUND_MUTABLE")) == 0)
		{
			return 36;
		}
		return IndependentWrite(Scenario) ? 73 : 31;
	}

	static FString IndependentNeedle(const TCHAR* Scenario, const TCHAR* Shape)
	{
		if (FCString::Strcmp(Shape, TEXT("HELPER_CALL")) == 0)
		{
			return TEXT("return InvokeRegisteredProperty_");
		}
		if (IndependentFault(Scenario))
		{
			return TEXT("return 1 / Zero;");
		}
		if (IndependentWrite(Scenario))
		{
			return FCString::Strcmp(Shape, TEXT("PARENTHESIZED")) == 0
				? TEXT("((Receiver.Value)) = 73;")
				: TEXT("Receiver.Value =");
		}
		if (IndependentCompound(Scenario))
		{
			return FCString::Strcmp(Shape, TEXT("PARENTHESIZED")) == 0
				? TEXT("((Receiver.Value)) += 5;")
				: TEXT("Receiver.Value +=");
		}
		if (FCString::Strcmp(Shape, TEXT("PARENTHESIZED")) == 0)
		{
			return TEXT("return (((Receiver.Value)));");
		}
		if (FCString::Strcmp(Shape, TEXT("MULTILINE")) == 0)
		{
			return TEXT("Receiver.Value;");
		}
		return TEXT("return Receiver.Value;");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kScenarios[] = {
			TEXT("GETTER_READ_MUTABLE"), TEXT("GETTER_READ_CONST"), TEXT("GETTER_NONCONST_READ_MUTABLE"),
			TEXT("GETTER_NONCONST_READ_CONST_REJECTED"), TEXT("GETTER_WRITE_MISSING"),
			TEXT("GETTER_COMPOUND_MISSING_SET"), TEXT("SETTER_WRITE_MUTABLE"),
			TEXT("SETTER_WRITE_CONST_REJECTED"), TEXT("SETTER_READ_MISSING"),
			TEXT("SETTER_COMPOUND_MISSING_GET"), TEXT("BOTH_READ_MUTABLE"), TEXT("BOTH_WRITE_MUTABLE"),
			TEXT("BOTH_COMPOUND_MUTABLE"), TEXT("BOTH_COMPOUND_CONST_REJECTED"), TEXT("RECURSIVE_GETTER"),
			TEXT("RECURSIVE_SETTER"), TEXT("THROWING_GETTER"), TEXT("THROWING_SETTER")};
		static const TCHAR* const kShapes[] = {
			TEXT("SINGLE_LINE"), TEXT("MULTILINE"), TEXT("PARENTHESIZED"), TEXT("HELPER_CALL")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(72);
		for (int32 Index = 0; Index < 72; ++Index)
		{
			const TCHAR* const Scenario = kScenarios[Index / 4];
			const TCHAR* const Shape = kShapes[Index % 4];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-PROP-ACCESSOR-%s-%s"), Scenario, Shape);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Scenario);
			Cell.bFault = !Cell.bReject && IndependentFault(Scenario);
			Cell.Expected = IndependentExpected(Scenario);
			Cell.Needle = IndependentNeedle(Scenario, Shape);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.PropAccessorGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][PropAccessorGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EPropAccessorScenario;
	using AngelscriptTest::Generate::EPropAccessorSourceShape;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FPropAccessorGenerator;
	using AngelscriptTest::Generate::FPropAccessorParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FPropAccessorGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-PROP-ACCESSOR"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangPropAccessorGetterReadMutableSingleLine"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("PropAccessorGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("PropAccessorGenerator dump path=%s cases=72 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (44));
	REQUIRE((Cases.Num()) == (72));
	REQUIRE((RejectIds.Num()) == (28));

	int32 RejectCount = 0;
	int32 FaultCount = 0;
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
			FString RejectBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, RejectBody));
			CHECK(RejectBody.Contains(Expected.Needle));
		}
		else if (Expected.bFault)
		{
			++FaultCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK((Cases[Index].ExpectedException) == (FString(TEXT("Divide by zero"))));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("CreateRegisteredProperty")));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		}
	}
	CHECK((RejectCount) == (28));
	CHECK((FaultCount) == (8));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangPropAccessorGetterReadMutableSingleLine()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangPropAccessorGetterNonconstReadConstRejected")));
	CHECK((CountOccurrences(Aggregate, TEXT("class FRegisteredProperty\n"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("FRegisteredProperty CreateRegisteredProperty(int Value)"))) == (1));

	FPropAccessorParams DefaultParams;
	CHECK(Generator.BuildRegisteredPropertySource(DefaultParams).Contains(TEXT("int Entry()")));
	FPropAccessorParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildRegisteredPropertySource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/PropAccessorGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		if (Expected.bReject)
		{
			continue;
		}
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(TEXT("CreateRegisteredProperty(31)")));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		if (Expected.bFault)
		{
			CHECK(Generator.BuildCaseSource(Expected.CaseId).Contains(TEXT("return 1 / Zero;")));
		}
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FPropAccessorParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildRegisteredPropertySource(InvalidName).IsEmpty());
	FPropAccessorParams InvalidEnum = DefaultParams;
	InvalidEnum.Scenario = static_cast<EPropAccessorScenario>(18);
	CHECK(Generator.BuildRegisteredPropertySource(InvalidEnum).IsEmpty());
	FPropAccessorParams RejectParams = DefaultParams;
	RejectParams.Scenario = EPropAccessorScenario::GetterWriteMissing;
	CHECK(Generator.BuildRegisteredPropertySource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Expected));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-PROP-ACCESSOR-"))) == (72));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (28));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/PropAccessorGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("PropAccessorGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

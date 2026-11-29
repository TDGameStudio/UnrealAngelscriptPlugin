#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestSwitchGenerator.h"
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
		int32 Expected = 0;
		bool bReject = false;
		bool bFault = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CF-SWITCH-INT8-FIRST-BREAK");

	static int32 IndependentTraceSeed(const TCHAR* Case)
	{
		if (FCString::Strcmp(Case, TEXT("FIRST")) == 0)
		{
			return 11;
		}
		if (FCString::Strcmp(Case, TEXT("MIDDLE")) == 0)
		{
			return 12;
		}
		if (FCString::Strcmp(Case, TEXT("LAST")) == 0)
		{
			return 13;
		}
		if (FCString::Strcmp(Case, TEXT("DEFAULT")) == 0)
		{
			return 14;
		}
		if (FCString::Strcmp(Case, TEXT("NO_MATCH")) == 0)
		{
			return 15;
		}
		if (FCString::Strcmp(Case, TEXT("FALLTHROUGH")) == 0)
		{
			return 16;
		}
		return 17;
	}

	static bool IndependentReject(const TCHAR* Selector, const TCHAR* Case, const TCHAR* Exit)
	{
		if (FCString::Strcmp(Selector, TEXT("UNSUPPORTED")) == 0)
		{
			return true;
		}
		if (FCString::Strcmp(Case, TEXT("DUPLICATE")) == 0 || FCString::Strcmp(Case, TEXT("NON_CONSTANT")) == 0)
		{
			return true;
		}
		return (FCString::Strcmp(Case, TEXT("DEFAULT")) == 0 || FCString::Strcmp(Case, TEXT("NO_MATCH")) == 0)
			&& FCString::Strcmp(Exit, TEXT("FALLTHROUGH")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Selector, const TCHAR* Case, const TCHAR* Exit)
	{
		int32 Value = IndependentTraceSeed(Case) + (FCString::Strcmp(Case, TEXT("FALLTHROUGH")) == 0 ? 1 : 0);
		if (FCString::Strcmp(Selector, TEXT("BOUNDARY")) == 0)
		{
			Value += 6;
		}
		if (FCString::Strcmp(Exit, TEXT("FALLTHROUGH")) == 0)
		{
			Value += 100;
		}
		else if (FCString::Strcmp(Exit, TEXT("RETURN")) == 0)
		{
			Value += 200;
		}
		return Value;
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kSelectors[] = {
			TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"),
			TEXT("UINT8"), TEXT("UINT16"), TEXT("UINT"), TEXT("UINT64"),
			TEXT("ENUM"), TEXT("TYPEDEF"), TEXT("BOUNDARY"), TEXT("UNSUPPORTED")};
		static const TCHAR* const kCases[] = {
			TEXT("FIRST"), TEXT("MIDDLE"), TEXT("LAST"), TEXT("DEFAULT"), TEXT("NO_MATCH"),
			TEXT("FALLTHROUGH"), TEXT("GROUPED"), TEXT("DUPLICATE"), TEXT("NON_CONSTANT")};
		static const TCHAR* const kExits[] = {TEXT("BREAK"), TEXT("FALLTHROUGH"), TEXT("RETURN"), TEXT("EXCEPTION")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(432);
		for (int32 Index = 0; Index < 432; ++Index)
		{
			const TCHAR* const Selector = kSelectors[Index / 36];
			const TCHAR* const Case = kCases[(Index / 4) % 9];
			const TCHAR* const Exit = kExits[Index % 4];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-CF-SWITCH-%s-%s-%s"), Selector, Case, Exit);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Selector, Case, Exit);
			Cell.bFault = !Cell.bReject && FCString::Strcmp(Exit, TEXT("EXCEPTION")) == 0;
			Cell.Expected = (Cell.bReject || Cell.bFault) ? 0 : IndependentExpected(Selector, Case, Exit);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.SwitchGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][SwitchGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::ESwitchCase;
	using AngelscriptTest::Generate::ESwitchExit;
	using AngelscriptTest::Generate::ESwitchSelector;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FSwitchGenerator;
	using AngelscriptTest::Generate::FSwitchParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FSwitchGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-CF-SWITCH"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangCfSwitchInt8FirstBreak"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("SwitchGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("SwitchGenerator dump path=%s cases=432 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (286));
	REQUIRE((Cases.Num()) == (432));
	REQUIRE((RejectIds.Num()) == (146));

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
			CHECK(RejectSource.Contains(TEXT("switch (Value)")));
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
		}
		else if (Expected.bFault)
		{
			++FaultCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK((Cases[Index].ExpectedException) == (FString(TEXT("Divide by zero"))));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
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
	CHECK((RejectCount) == (146));
	CHECK((FaultCount) == (77));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangCfSwitchInt8FirstBreak()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangCfSwitchUnsupported")));

	FSwitchParams DefaultParams;
	CHECK(Generator.BuildSwitchSource(DefaultParams).Contains(TEXT("int Entry()")));
	FSwitchParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildSwitchSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/SwitchGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		if (Expected.bReject)
		{
			continue;
		}
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(TEXT("switch (Value)")));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FSwitchParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildSwitchSource(InvalidName).IsEmpty());
	FSwitchParams InvalidEnum = DefaultParams;
	InvalidEnum.Selector = static_cast<ESwitchSelector>(12);
	CHECK(Generator.BuildSwitchSource(InvalidEnum).IsEmpty());
	FSwitchParams RejectParams = DefaultParams;
	RejectParams.Selector = ESwitchSelector::Unsupported;
	CHECK(Generator.BuildSwitchSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-CF-SWITCH-"))) == (432));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (146));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/SwitchGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("SwitchGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

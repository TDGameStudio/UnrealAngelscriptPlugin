#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestTransferValidityGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CF-TRANSFER-VALIDITY-FUNCTION-BREAK");

	static bool IndependentReject(const TCHAR* Placement, const TCHAR* Transfer)
	{
		if (FCString::Strcmp(Placement, TEXT("FUNCTION")) == 0 || FCString::Strcmp(Placement, TEXT("BRANCH")) == 0)
		{
			return true;
		}
		return FCString::Strcmp(Placement, TEXT("SWITCH")) == 0 && FCString::Strcmp(Transfer, TEXT("CONTINUE")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Placement, const TCHAR* Transfer)
	{
		if (FCString::Strcmp(Placement, TEXT("LOOP")) == 0 && FCString::Strcmp(Transfer, TEXT("CONTINUE")) == 0)
		{
			return 5;
		}
		return 3;
	}

	static FString IndependentNeedle(const TCHAR* Placement, const TCHAR* Transfer)
	{
		if (FCString::Strcmp(Placement, TEXT("FUNCTION")) == 0)
		{
			return FCString::Strcmp(Transfer, TEXT("CONTINUE")) == 0 ? TEXT("\tcontinue;") : TEXT("\tbreak;");
		}
		if (FCString::Strcmp(Placement, TEXT("BRANCH")) == 0)
		{
			return TEXT("if (true)");
		}
		if (FCString::Strcmp(Placement, TEXT("SWITCH")) == 0)
		{
			return TEXT("switch (1)");
		}
		return TEXT("for (int Index = 0; Index < 2; ++Index)");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kPlacements[] = {TEXT("FUNCTION"), TEXT("BRANCH"), TEXT("SWITCH"), TEXT("LOOP")};
		static const TCHAR* const kTransfers[] = {TEXT("BREAK"), TEXT("CONTINUE")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(8);
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const TCHAR* const Placement = kPlacements[Index / 2];
			const TCHAR* const Transfer = kTransfers[Index % 2];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-CF-TRANSFER-VALIDITY-%s-%s"), Placement, Transfer);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Placement, Transfer);
			Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Placement, Transfer);
			Cell.Needle = IndependentNeedle(Placement, Transfer);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.TransferValidityGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][TransferValidityGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::ETransferValidityPlacement;
	using AngelscriptTest::Generate::ETransferValidityTransfer;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FTransferValidityGenerator;
	using AngelscriptTest::Generate::FTransferValidityParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FTransferValidityGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-CF-TRANSFER-VALIDITY"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangCfTransferValidityFunctionBreak"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("TransferValidityGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("TransferValidityGenerator dump path=%s cases=8 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (3));
	REQUIRE((Cases.Num()) == (8));
	REQUIRE((RejectIds.Num()) == (5));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangCfTransferValiditySwitchBreak()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangCfTransferValidityFunctionBreak()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/TransferValidityGenerator/RepresentativeSources.as"));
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
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			if (Representative.Contains(Expected.EntryName))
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
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			if (Representative.Contains(Expected.EntryName))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK((GeneratedBody) == (GoldBody));
			}
		}
	}
	CHECK((RejectCount) == (5));

	const FString OwnedReject = Generator.BuildRejectSource(ProbeCaseId);
	CHECK((Generator.BuildRejectSource(ProbeCaseId)) == (OwnedReject));

	FTransferValidityParams DefaultParams;
	CHECK(Generator.BuildValiditySource(DefaultParams).IsEmpty());
	FTransferValidityParams LoopBreak;
	LoopBreak.Placement = ETransferValidityPlacement::Loop;
	CHECK(Generator.BuildValiditySource(LoopBreak).Contains(TEXT("int Entry()")));
	LoopBreak.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildValiditySource(LoopBreak).Contains(TEXT("int ProbeEntry()")));
	LoopBreak.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildValiditySource(LoopBreak).IsEmpty());
	LoopBreak.FunctionName.Reset();
	LoopBreak.Placement = static_cast<ETransferValidityPlacement>(4);
	CHECK(Generator.BuildValiditySource(LoopBreak).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-CF-TRANSFER-VALIDITY-"))) == (8));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (5));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/TransferValidityGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("TransferValidityGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

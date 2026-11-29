#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestStatementTransferGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace StatementTransferGeneratorTest
{
constexpr int32 StatementAxisCount = 8;
constexpr int32 CountAxisCount = 4;
constexpr int32 TransferAxisCount = 8;
constexpr int32 NestingAxisCount = 6;
constexpr int32 TotalCells = StatementAxisCount * CountAxisCount * TransferAxisCount * NestingAxisCount;
constexpr int32 FaultCells = StatementAxisCount * CountAxisCount * NestingAxisCount;
constexpr int32 NormalCells = TotalCells - FaultCells;

constexpr const TCHAR* CatalogExample = TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER-IF-ZERO-NONE-NONE");

struct FStatementExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString StatementNeedle;
	int32 ExpectedReturn = 0;
	bool bFault = false;
};

const TCHAR* const kStatements[StatementAxisCount] = {
	TEXT("IF"), TEXT("IF_ELSE"), TEXT("ELSE_IF"), TEXT("WHILE"),
	TEXT("DO_WHILE"), TEXT("FOR"), TEXT("SWITCH"), TEXT("NESTED_BLOCK")};
const TCHAR* const kCounts[CountAxisCount] = {
	TEXT("ZERO"), TEXT("ONE"), TEXT("TWO"), TEXT("MANY")};
const TCHAR* const kTransfers[TransferAxisCount] = {
	TEXT("NONE"), TEXT("BREAK_LOOP"), TEXT("BREAK_SWITCH"), TEXT("CONTINUE"),
	TEXT("EARLY_RETURN"), TEXT("NESTED_RETURN"), TEXT("FALLTHROUGH"), TEXT("EXCEPTION")};
const TCHAR* const kNestings[NestingAxisCount] = {
	TEXT("NONE"), TEXT("SAME_KIND"), TEXT("MIXED_LOOP"), TEXT("LOOP_SWITCH"),
	TEXT("BRANCH_LOOP"), TEXT("THREE_LEVEL")};

const int32 kStatementWeight[StatementAxisCount] = {1, 2, 3, 4, 5, 6, 7, 8};
const int32 kCountLimit[CountAxisCount] = {0, 1, 2, 4};
const int32 kNestingWeight[NestingAxisCount] = {0, 10, 20, 30, 40, 50};

const TCHAR* const kStatementNeedle[StatementAxisCount] = {
	TEXT("if (Index >= 0)"),
	TEXT("if ((Index & 1) == 0)"),
	TEXT("else if (Index >= 0)"),
	TEXT("Trace += 4;"),
	TEXT("Trace += 5;"),
	TEXT("Trace += 6;"),
	TEXT("switch (Index & 1)"),
	TEXT("Trace += 8;")};

int32 IndependentExpected(const int32 StatementIndex, const int32 CountIndex, const int32 TransferIndex, const int32 NestingIndex)
{
	if (TransferIndex == 7)
	{
		return 0; // EXCEPTION: fault, no integer expectation.
	}
	const int32 Limit = kCountLimit[CountIndex];
	if (Limit == 0)
	{
		return 0;
	}
	const int32 PerIteration = kStatementWeight[StatementIndex] + kNestingWeight[NestingIndex];
	switch (TransferIndex)
	{
	case 1: // BREAK_LOOP
		return PerIteration + 10;
	case 4: // EARLY_RETURN
		return PerIteration + 20;
	case 5: // NESTED_RETURN
		return PerIteration + 30;
	case 2: // BREAK_SWITCH
	case 6: // FALLTHROUGH
		return Limit * (PerIteration + 11);
	case 3: // CONTINUE
		return Limit * (PerIteration + 10);
	default: // NONE
		return Limit * (PerIteration + 1);
	}
}

TArray<FStatementExpectedCell> BuildExpectedCells()
{
	TArray<FStatementExpectedCell> Cells;
	Cells.SetNum(TotalCells);
	int32 Index = 0;
	for (int32 StatementIndex = 0; StatementIndex < StatementAxisCount; ++StatementIndex)
	{
		for (int32 CountIndex = 0; CountIndex < CountAxisCount; ++CountIndex)
		{
			for (int32 TransferIndex = 0; TransferIndex < TransferAxisCount; ++TransferIndex)
			{
				for (int32 NestingIndex = 0; NestingIndex < NestingAxisCount; ++NestingIndex)
				{
					FStatementExpectedCell& Cell = Cells[Index];
					Cell.CaseId = FString::Printf(
						TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER-%s-%s-%s-%s"),
						kStatements[StatementIndex],
						kCounts[CountIndex],
						kTransfers[TransferIndex],
						kNestings[NestingIndex]);
					Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
					Cell.StatementNeedle = kStatementNeedle[StatementIndex];
					Cell.bFault = TransferIndex == 7;
					Cell.ExpectedReturn = IndependentExpected(StatementIndex, CountIndex, TransferIndex, NestingIndex);
					++Index;
				}
			}
		}
	}
	return Cells;
}
}

namespace
{
	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.StatementTransferGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][StatementTransferGenerator]")
{
	using StatementTransferGeneratorTest::BuildExpectedCells;
	using StatementTransferGeneratorTest::CatalogExample;
	using StatementTransferGeneratorTest::FaultCells;
	using StatementTransferGeneratorTest::FStatementExpectedCell;
	using StatementTransferGeneratorTest::NormalCells;
	using StatementTransferGeneratorTest::TotalCells;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EStatementCount;
	using AngelscriptTest::Generate::EStatementKind;
	using AngelscriptTest::Generate::EStatementNesting;
	using AngelscriptTest::Generate::EStatementTransfer;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FStatementTransferGenerator;
	using AngelscriptTest::Generate::FStatementTransferParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FStatementExpectedCell> ExpectedCells = BuildExpectedCells();
	FStatementTransferGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER"))));
	CHECK((MakeCanonicalEntryName(CatalogExample)) == (FString(TEXT("EntryLangCfStatementCountTransferIfZeroNoneNone"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile = AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("StatementTransferGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("StatementTransferGenerator dump path=%s cases=%d wrote=%s error=%s"),
		*OutputFile,
		TotalCells,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (TotalCells));
	REQUIRE((Cases.Num()) == (TotalCells));
	REQUIRE((ExpectedCells.Num()) == (TotalCells));

	// Complete ordered cell partition, category membership, and typed expectations.
	int32 FaultCount = 0;
	int32 NormalCount = 0;
	bool bFoundCatalogExample = false;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FStatementExpectedCell& Expected = ExpectedCells[Index];
		const FGeneratedCaseInfo& Info = Cases[Index];
		CHECK((Info.CaseId) == (Expected.CaseId));
		CHECK((Info.EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Info.Execution == EGeneratedCaseExecution::Standalone);
		CHECK_FALSE(Info.bLimitedObservation);
		if (Expected.CaseId == CatalogExample)
		{
			bFoundCatalogExample = true;
		}
		if (Expected.bFault)
		{
			++FaultCount;
			CHECK(Info.Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK_FALSE(Info.ExpectedReturn.IsSet());
			CHECK((Info.ExpectedException) == (FString(TEXT("Divide by zero"))));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
		}
		else
		{
			++NormalCount;
			CHECK(Info.Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Info.ExpectedReturn.IsSet());
			CHECK(Info.ExpectedException.IsEmpty());
			CHECK((Info.ExpectedReturn.Get(MIN_int32)) == (Expected.ExpectedReturn));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.ExpectedReturn));
		}
	}
	CHECK((FaultCount) == (FaultCells));
	CHECK((NormalCount) == (NormalCells));
	CHECK(bFoundCatalogExample);

	// Byte-stable aggregate and dump.
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-CF-STATEMENT-COUNT-TRANSFER-"))) == (TotalCells));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (0));
	CHECK((CountOccurrences(Dump, TEXT("// Outcome: RuntimeException"))) == (FaultCells));
	CHECK((CountOccurrences(Dump, TEXT("// ExpectedException: Divide by zero"))) == (FaultCells));
	CHECK((CountOccurrences(Dump, TEXT("// Outcome: ReturnValue"))) == (NormalCells));

	// Every cell: owned source construction and aggregate/dump body agreement.
	const FString Representative = LoadGold(TEXT("LanguageGenerators/StatementTransferGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	using namespace AngelscriptTest::Generate::TestSupport;
	const TMap<FStringView, FStringView> AggregateIndex = IndexEntryFunctions(Aggregate);
	const TMap<FStringView, FStringView> DumpIndex = IndexEntryFunctions(Dump);
	const TMap<FStringView, FStringView> RepresentativeIndex = IndexEntryFunctions(Representative);
	int32 GoldMatches = 0;
	for (const FStatementExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
		CHECK(CaseSource.Len() > 0);
		CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (CaseSource));

		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.StatementNeedle));
		CHECK(GeneratedBody.Contains(TEXT("return Trace;")));
		if (Expected.bFault)
		{
			CHECK(GeneratedBody.Contains(TEXT("Trace += 1 / ExceptionDivisor;")));
		}

		const FStringView* AggregateBody = AggregateIndex.Find(FStringView(Expected.EntryName));
		REQUIRE(AggregateBody != nullptr);
		CHECK((*AggregateBody) == FStringView(GeneratedBody));
		const FStringView* DumpBody = DumpIndex.Find(FStringView(Expected.EntryName));
		REQUIRE(DumpBody != nullptr);
		CHECK((*DumpBody) == (*AggregateBody));

		if (const FStringView* GoldBody = RepresentativeIndex.Find(FStringView(Expected.EntryName)))
		{
			CHECK(FStringView(GeneratedBody) == (*GoldBody));
			++GoldMatches;
		}
	}
	CHECK((GoldMatches) == (23));

	// Distinct transfer and nesting operation text (typed operands, not just an integer).
	CHECK(Generator.BuildCaseSource(
		TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER-IF-ONE-EARLY_RETURN-NONE")).Contains(TEXT("return Trace + 20;")));
	CHECK(Generator.BuildCaseSource(
		TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER-IF-ONE-NESTED_RETURN-NONE")).Contains(TEXT("return Trace + 30;")));
	CHECK(Generator.BuildCaseSource(
		TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER-IF-ONE-CONTINUE-NONE")).Contains(TEXT("continue;")));
	CHECK(Generator.BuildCaseSource(
		TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER-IF-ONE-FALLTHROUGH-NONE")).Contains(TEXT("case 1:")));
	CHECK(Generator.BuildCaseSource(
		TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER-IF-ONE-NONE-SAME_KIND")).Contains(TEXT("for (int SameKind = 0; SameKind < 1; ++SameKind)")));
	CHECK(Generator.BuildCaseSource(
		TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER-IF-ONE-NONE-MIXED_LOOP")).Contains(TEXT("int MixedLoop = 0;")));
	CHECK(Generator.BuildCaseSource(
		TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER-IF-ONE-NONE-BRANCH_LOOP")).Contains(TEXT("for (int BranchLoop = 0; BranchLoop < 1; ++BranchLoop)")));
	CHECK(Generator.BuildCaseSource(
		TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER-IF-ONE-NONE-THREE_LEVEL")).Contains(TEXT("int ThreeLevel = 0;")));

	// Identity, owned source, and FunctionName behavior.
	const FString OwnedCatalog = Generator.BuildCaseSource(CatalogExample);
	CHECK(OwnedCatalog.Contains(TEXT("int EntryLangCfStatementCountTransferIfZeroNoneNone()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangCfStatementCountTransferIfZeroNoneNone()")));

	FStatementTransferParams DefaultParams;
	const FString DefaultSingle = Generator.BuildStatementTransferSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FStatementTransferParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildStatementTransferSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	FStatementTransferParams ExceptionParams;
	ExceptionParams.Transfer = EStatementTransfer::Exception;
	ExceptionParams.Count = EStatementCount::One;
	const FString ExceptionSingle = Generator.BuildStatementTransferSource(ExceptionParams);
	CHECK(ExceptionSingle.Contains(TEXT("Trace += 1 / ExceptionDivisor;")));

	// Invalid inputs return empty with no partial module.
	FStatementTransferParams InvalidName = DefaultParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildStatementTransferSource(InvalidName).IsEmpty());
	FStatementTransferParams InvalidEnum = DefaultParams;
	InvalidEnum.Statement = static_cast<EStatementKind>(StatementTransferGeneratorTest::StatementAxisCount);
	CHECK(Generator.BuildStatementTransferSource(InvalidEnum).IsEmpty());
	FStatementTransferParams InvalidTransfer = DefaultParams;
	InvalidTransfer.Transfer = static_cast<EStatementTransfer>(StatementTransferGeneratorTest::TransferAxisCount);
	CHECK(Generator.BuildStatementTransferSource(InvalidTransfer).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	// A real expected zero (ZERO count, non-fault) stays a populated optional.
	const FString ZeroCaseId = TEXT("LANG-CF-STATEMENT-COUNT-TRANSFER-IF-ZERO-NONE-NONE");
	CHECK((Generator.GetExpected(ZeroCaseId)) == (0));
	bool bFoundZeroCase = false;
	for (const FGeneratedCaseInfo& Info : Cases)
	{
		if (Info.CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Info.ExpectedReturn.IsSet());
			CHECK((Info.ExpectedReturn.Get(MIN_int32)) == (0));
		}
	}
	CHECK(bFoundZeroCase);

	// Isolation: mutating a returned list does not affect a later enumeration.
	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].ExpectedReturn));

	// Retained failure artifact and write-error probes.
	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/StatementTransferGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\StatementTransferGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/StatementTransferGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("StatementTransferGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

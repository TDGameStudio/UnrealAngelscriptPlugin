#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestNestedTargetGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace NestedTargetGeneratorTest
{
struct FNestedExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString ShapeNeedle;
	FString TransferNeedle;
	int32 Expected = 0;
};

constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CF-NESTED-TARGETS-NESTED_LOOP-BREAK-INNER");

int32 IndependentTrace(const TCHAR* Nesting, const TCHAR* Transfer, const TCHAR* Target)
{
	int32 Trace = 0;
	const bool bInner = FCString::Strcmp(Target, TEXT("INNER")) == 0;
	for (int32 Outer = 0; Outer < 2; ++Outer)
	{
		Trace += 1;
		if (FCString::Strcmp(Nesting, TEXT("NESTED_LOOP")) == 0)
		{
			for (int32 Inner = 0; Inner < 2; ++Inner)
			{
				Trace += 10;
				if (bInner)
				{
					if (FCString::Strcmp(Transfer, TEXT("BREAK")) == 0)
					{
						break;
					}
					if (FCString::Strcmp(Transfer, TEXT("CONTINUE")) == 0)
					{
						continue;
					}
					return Trace;
				}
			}
		}
		else if (FCString::Strcmp(Nesting, TEXT("BRANCH_LOOP")) == 0)
		{
			Trace += 2;
			for (int32 Inner = 0; Inner < 2; ++Inner)
			{
				Trace += 10;
				if (bInner)
				{
					if (FCString::Strcmp(Transfer, TEXT("BREAK")) == 0)
					{
						break;
					}
					if (FCString::Strcmp(Transfer, TEXT("CONTINUE")) == 0)
					{
						continue;
					}
					return Trace;
				}
			}
		}
		else
		{
			for (int32 Middle = 0; Middle < 2; ++Middle)
			{
				Trace += 10;
				for (int32 Inner = 0; Inner < 2; ++Inner)
				{
					Trace += 100;
					if (bInner)
					{
						if (FCString::Strcmp(Transfer, TEXT("BREAK")) == 0)
						{
							break;
						}
						if (FCString::Strcmp(Transfer, TEXT("CONTINUE")) == 0)
						{
							continue;
						}
						return Trace;
					}
				}
			}
		}
		Trace += 1000;
		if (!bInner)
		{
			if (FCString::Strcmp(Transfer, TEXT("BREAK")) == 0)
			{
				break;
			}
			if (FCString::Strcmp(Transfer, TEXT("CONTINUE")) == 0)
			{
				continue;
			}
			return Trace;
		}
		Trace += 10000;
	}
	return Trace;
}

TArray<FNestedExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kNestings[] = {TEXT("NESTED_LOOP"), TEXT("BRANCH_LOOP"), TEXT("THREE_LEVEL")};
	static const TCHAR* const kTransfers[] = {TEXT("BREAK"), TEXT("CONTINUE"), TEXT("RETURN")};
	static const TCHAR* const kTargets[] = {TEXT("INNER"), TEXT("OUTER")};
	TArray<FNestedExpectedCell> Cells;
	Cells.SetNum(18);
	for (int32 Index = 0; Index < 18; ++Index)
	{
		const TCHAR* const Nesting = kNestings[Index / 6];
		const TCHAR* const Transfer = kTransfers[(Index / 2) % 3];
		const TCHAR* const Target = kTargets[Index % 2];
		FNestedExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CF-NESTED-TARGETS-%s-%s-%s"), Nesting, Transfer, Target);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		if (FCString::Strcmp(Nesting, TEXT("BRANCH_LOOP")) == 0)
		{
			Cell.ShapeNeedle = TEXT("if (Outer >= 0)");
		}
		else if (FCString::Strcmp(Nesting, TEXT("THREE_LEVEL")) == 0)
		{
			Cell.ShapeNeedle = TEXT("for (int Middle = 0; Middle < 2; ++Middle)");
		}
		else
		{
			Cell.ShapeNeedle = TEXT("for (int Inner = 0; Inner < 2; ++Inner)");
		}
		if (FCString::Strcmp(Transfer, TEXT("RETURN")) == 0)
		{
			Cell.TransferNeedle = TEXT("return Trace;");
		}
		else if (FCString::Strcmp(Transfer, TEXT("CONTINUE")) == 0)
		{
			Cell.TransferNeedle = TEXT("continue;");
		}
		else
		{
			Cell.TransferNeedle = TEXT("break;");
		}
		Cell.Expected = IndependentTrace(Nesting, Transfer, Target);
	}
	return Cells;
}
}

namespace
{
	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.NestedTargetGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][NestedTargetGenerator]")
{
	using NestedTargetGeneratorTest::BuildExpectedCells;
	using NestedTargetGeneratorTest::FNestedExpectedCell;
	using NestedTargetGeneratorTest::ProbeCaseId;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::ENestedTargetNesting;
	using AngelscriptTest::Generate::ENestedTargetSite;
	using AngelscriptTest::Generate::ENestedTargetTransfer;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FNestedTargetGenerator;
	using AngelscriptTest::Generate::FNestedTargetParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FNestedExpectedCell> ExpectedCells = BuildExpectedCells();
	FNestedTargetGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-CF-NESTED-TARGETS"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangCfNestedTargetsNestedLoopBreakInner"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("NestedTargetGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("NestedTargetGenerator dump path=%s cases=18 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (18));
	REQUIRE((Cases.Num()) == (18));
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FNestedExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
	}

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangCfNestedTargetsNestedLoopBreakInner()")));

	FNestedTargetParams DefaultParams;
	CHECK(Generator.BuildNestedSource(DefaultParams).Contains(TEXT("int Entry()")));
	FNestedTargetParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildNestedSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/NestedTargetGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FNestedExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.ShapeNeedle));
		CHECK(GeneratedBody.Contains(Expected.TransferNeedle));
		CHECK(GeneratedBody.Contains(TEXT("return Trace;")));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FNestedTargetParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildNestedSource(InvalidName).IsEmpty());
	FNestedTargetParams InvalidEnum = DefaultParams;
	InvalidEnum.Nesting = static_cast<ENestedTargetNesting>(3);
	CHECK(Generator.BuildNestedSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Expected));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-CF-NESTED-TARGETS-"))) == (18));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/NestedTargetGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("NestedTargetGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

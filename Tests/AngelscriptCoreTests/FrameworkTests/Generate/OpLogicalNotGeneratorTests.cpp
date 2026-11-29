#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpLogicalNotGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace OpLogicalNotGeneratorTest
{
struct FLogicalNotExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString OperandNeedle;
	FString LiteralNeedle;
	int32 Expected = 0;
};

constexpr const TCHAR* ProbeCaseId = TEXT("LANG-OP-LOGICAL-NOT-MUTABLE_LVALUE-FALSE");
constexpr const TCHAR* ZeroCaseId = TEXT("LANG-OP-LOGICAL-NOT-MUTABLE_LVALUE-TRUE");

FString IndependentOperandNeedle(const TCHAR* Category)
{
	if (FCString::Strcmp(Category, TEXT("CONST_LVALUE")) == 0)
	{
		return TEXT("const bool Value = Input;");
	}
	if (FCString::Strcmp(Category, TEXT("TEMPORARY")) == 0)
	{
		return TEXT("!MakeLogicalNotTemporary(ObserveNotOperand(Input))");
	}
	if (FCString::Strcmp(Category, TEXT("FIELD")) == 0)
	{
		return TEXT("!ObserveNotOperand(Owner.Value)");
	}
	if (FCString::Strcmp(Category, TEXT("ALIAS")) == 0)
	{
		return TEXT("ApplyLogicalNotAlias(Value)");
	}
	return TEXT("!ObserveNotOperand(Value)");
}

TArray<FLogicalNotExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kCategories[] = {
		TEXT("MUTABLE_LVALUE"), TEXT("CONST_LVALUE"), TEXT("TEMPORARY"), TEXT("FIELD"), TEXT("ALIAS")};
	static const TCHAR* const kValues[] = {TEXT("FALSE"), TEXT("TRUE")};

	TArray<FLogicalNotExpectedCell> Cells;
	Cells.SetNum(10);
	for (int32 Index = 0; Index < 10; ++Index)
	{
		const TCHAR* const Category = kCategories[Index / 2];
		const TCHAR* const Value = kValues[Index % 2];
		const bool bTrue = FCString::Strcmp(Value, TEXT("TRUE")) == 0;
		FLogicalNotExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-OP-LOGICAL-NOT-%s-%s"), Category, Value);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.OperandNeedle = IndependentOperandNeedle(Category);
		Cell.LiteralNeedle = bTrue ? TEXT("bool Input = true;") : TEXT("bool Input = false;");
		Cell.Expected = bTrue ? 0 : 1;
	}
	return Cells;
}

FString ExpectedDeclaration(const FLogicalNotExpectedCell& Cell)
{
	return FString::Printf(TEXT("int %s()"), *Cell.EntryName);
}
}

namespace
{
	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpLogicalNotGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpLogicalNotGenerator]")
{
	using OpLogicalNotGeneratorTest::BuildExpectedCells;
	using OpLogicalNotGeneratorTest::ExpectedDeclaration;
	using OpLogicalNotGeneratorTest::FLogicalNotExpectedCell;
	using OpLogicalNotGeneratorTest::ProbeCaseId;
	using OpLogicalNotGeneratorTest::ZeroCaseId;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpLogicalNotCategory;
	using AngelscriptTest::Generate::EOpLogicalNotValue;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpLogicalNotGenerator;
	using AngelscriptTest::Generate::FOpLogicalNotParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FLogicalNotExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpLogicalNotGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-LOGICAL-NOT"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpLogicalNotMutableLvalueFalse"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpLogicalNotGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpLogicalNotGenerator dump path=%s cases=10 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (10));
	REQUIRE((Cases.Num()) == (10));
	REQUIRE((ExpectedCells.Num()) == (10));

	int32 RejectCount = 0;
	int32 ZeroCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FLogicalNotExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (ExpectedDeclaration(Expected)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		CHECK(Cases[Index].ExpectedException.IsEmpty());
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("ObserveNotOperand")));
		CHECK_FALSE(Cases[Index].bLimitedObservation);
		if (Expected.Expected == 0)
		{
			++ZeroCount;
		}
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
	}
	CHECK((RejectCount) == (0));
	CHECK((ZeroCount) == (5));

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK((OwnedAgain) == (OwnedCase));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangOpLogicalNotMutableLvalueFalse()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangOpLogicalNotMutableLvalueFalse()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));
	CHECK((CountOccurrences(Aggregate, TEXT("struct FLogicalNotOwner"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("bool MakeLogicalNotTemporary"))) == (1));

	FOpLogicalNotParams DefaultParams;
	const FString DefaultSingle = Generator.BuildLogicalNotSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FOpLogicalNotParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildLogicalNotSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpLogicalNotGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FLogicalNotExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.LiteralNeedle));
		CHECK(GeneratedBody.Contains(Expected.OperandNeedle));
		CHECK(GeneratedBody.Contains(TEXT("return Result ? 1 : 0;")));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FOpLogicalNotParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildLogicalNotSource(InvalidName).IsEmpty());
	FOpLogicalNotParams InvalidEnum = DefaultParams;
	InvalidEnum.Category = static_cast<EOpLogicalNotCategory>(5);
	CHECK(Generator.BuildLogicalNotSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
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

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Expected));

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/OpLogicalNotGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\OpLogicalNotGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-LOGICAL-NOT-"))) == (10));
	for (const FLogicalNotExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		FString AggregateBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
		CHECK((DumpBody) == (AggregateBody));
	}
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpLogicalNotGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpLogicalNotGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

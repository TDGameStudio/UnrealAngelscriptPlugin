#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestBranchConditionGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"


namespace BranchConditionGeneratorTest
{
struct FBranchExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString ConditionNeedle;
	FString FirstInit;
	FString SecondInit;
	int32 Packed = 0;
	bool bHasElse = false;
	bool bHasElseIf = false;
	bool bCrlf = false;
};

constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CF-BRANCH-CONDITION-DEPTH-IF-VARIABLE-FIRST-LF");
constexpr const TCHAR* ZeroCaseId = TEXT("LANG-CF-BRANCH-CONDITION-DEPTH-IF-VARIABLE-SECOND-LF");

int32 IndependentPacked(const FString& Branch, const FString& Condition, const FString& Selection)
{
	const bool bFirst = Selection == TEXT("FIRST");
	const bool bSecond = Selection == TEXT("SECOND");
	int32 Marker = 0;
	if (Branch == TEXT("IF"))
	{
		Marker = bFirst ? 10 : 0;
	}
	else if (Branch == TEXT("IF_ELSE"))
	{
		Marker = bFirst ? 10 : 20;
	}
	else
	{
		Marker = bFirst ? 10 : (bSecond ? 20 : 30);
	}

	int32 Calls = 0;
	if (Condition == TEXT("SIDE_EFFECT"))
	{
		Calls = (Branch == TEXT("ELSE_IF_CHAIN") && !bFirst) ? 2 : 1;
	}
	return Marker * 100 + Calls;
}

FString IndependentConditionNeedle(const FString& Condition, const FString& Name)
{
	if (Condition == TEXT("COMPARISON"))
	{
		return Name + TEXT(" == true");
	}
	if (Condition == TEXT("LOGICAL"))
	{
		return Name + TEXT(" && true");
	}
	if (Condition == TEXT("NEGATED"))
	{
		return FString::Printf(TEXT("!(%s == false)"), *Name);
	}
	if (Condition == TEXT("SIDE_EFFECT"))
	{
		return FString::Printf(TEXT("EvaluateBranchCondition(%s)"), *Name);
	}
	return Name;
}

TArray<FBranchExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kBranches[] = {TEXT("IF"), TEXT("IF_ELSE"), TEXT("ELSE_IF_CHAIN")};
	static const TCHAR* const kConditions[] = {
		TEXT("VARIABLE"), TEXT("COMPARISON"), TEXT("LOGICAL"), TEXT("NEGATED"), TEXT("SIDE_EFFECT")};
	static const TCHAR* const kSelections[] = {TEXT("FIRST"), TEXT("SECOND"), TEXT("NONE")};
	static const TCHAR* const kLineEndings[] = {TEXT("LF"), TEXT("CRLF")};

	TArray<FBranchExpectedCell> Cells;
	Cells.SetNum(45);
	for (int32 Index = 0; Index < 45; ++Index)
	{
		const TCHAR* const Branch = kBranches[Index / 30];
		const TCHAR* const Condition = kConditions[(Index / 6) % 5];
		const TCHAR* const Selection = kSelections[(Index / 2) % 3];
		const TCHAR* const LineEnding = kLineEndings[Index % 2];
		FBranchExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-CF-BRANCH-CONDITION-DEPTH-%s-%s-%s-%s"),
			Branch,
			Condition,
			Selection,
			LineEnding);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.ConditionNeedle = IndependentConditionNeedle(Condition, TEXT("FirstCondition"));
		Cell.FirstInit = FCString::Strcmp(Selection, TEXT("FIRST")) == 0
			? TEXT("bool FirstCondition = true;")
			: TEXT("bool FirstCondition = false;");
		Cell.SecondInit = FCString::Strcmp(Selection, TEXT("SECOND")) == 0
			? TEXT("bool SecondCondition = true;")
			: TEXT("bool SecondCondition = false;");
		Cell.Packed = IndependentPacked(Branch, Condition, Selection);
		Cell.bHasElse = FCString::Strcmp(Branch, TEXT("IF")) != 0;
		Cell.bHasElseIf = FCString::Strcmp(Branch, TEXT("ELSE_IF_CHAIN")) == 0;
		Cell.bCrlf = FCString::Strcmp(LineEnding, TEXT("CRLF")) == 0;
	}
	return Cells;
}

FString ExpectedDeclaration(const FBranchExpectedCell& Cell)
{
	return FString::Printf(TEXT("int %s()"), *Cell.EntryName);
}
}

using AngelscriptTest::Generate::TestSupport::CountOccurrences;
using AngelscriptTest::Generate::TestSupport::ExtractFunction;
using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
using AngelscriptTest::Generate::TestSupport::LoadGold;

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.BranchConditionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][BranchConditionGenerator]")
{
	using BranchConditionGeneratorTest::BuildExpectedCells;
	using BranchConditionGeneratorTest::ExpectedDeclaration;
	using BranchConditionGeneratorTest::FBranchExpectedCell;
	using BranchConditionGeneratorTest::ProbeCaseId;
	using BranchConditionGeneratorTest::ZeroCaseId;
	using AngelscriptTest::Generate::EBranchConditionBranch;
	using AngelscriptTest::Generate::EBranchConditionKind;
	using AngelscriptTest::Generate::EBranchConditionLineEnding;
	using AngelscriptTest::Generate::EBranchConditionSelection;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FBranchConditionGenerator;
	using AngelscriptTest::Generate::FBranchConditionParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;

	const TArray<FBranchExpectedCell> ExpectedCells = BuildExpectedCells();
	FBranchConditionGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CF-BRANCH-CONDITION-DEPTH")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangCfBranchConditionDepthIfVariableFirstLf")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("BranchConditionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("BranchConditionGenerator dump path=%s cases=45 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK(CaseCount == 45);
	REQUIRE(Cases.Num() == 45);
	REQUIRE(ExpectedCells.Num() == 45);

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FBranchExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		CHECK(Cases[Index].EntryDeclaration == ExpectedDeclaration(Expected));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Packed);
		CHECK(Cases[Index].ExpectedException.IsEmpty());
		CHECK_FALSE(Cases[Index].bLimitedObservation);
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("EvaluateBranchCondition")));
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("ReadBranchConditionCalls")));
		CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Packed);
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
	}
	CHECK(RejectCount == 0);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK(OwnedAgain == OwnedCase);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangCfBranchConditionDepthIfVariableFirstLf()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangCfBranchConditionDepthIfVariableFirstLf()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));
	CHECK_FALSE(OwnedCase.Contains(TEXT("\r")));

	FBranchConditionParams DefaultParams;
	DefaultParams.Branch = EBranchConditionBranch::If;
	DefaultParams.Condition = EBranchConditionKind::Variable;
	DefaultParams.Selection = EBranchConditionSelection::First;
	DefaultParams.LineEnding = EBranchConditionLineEnding::Lf;
	const FString DefaultSingle = Generator.BuildBranchSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FBranchConditionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildBranchSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/BranchConditionGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FBranchExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.FirstInit));
		CHECK(GeneratedBody.Contains(Expected.SecondInit));
		CHECK(GeneratedBody.Contains(Expected.ConditionNeedle));
		CHECK(GeneratedBody.Contains(
			TEXT("return BranchMarker * 100 + ReadBranchConditionCalls();")));
		if (Expected.bHasElseIf)
		{
			CHECK(GeneratedBody.Contains(TEXT("else if (")));
		}
		else
		{
			CHECK_FALSE(GeneratedBody.Contains(TEXT("else if (")));
		}
		if (Expected.bHasElse)
		{
			CHECK(GeneratedBody.Contains(TEXT("\telse")));
		}
		else
		{
			CHECK_FALSE(GeneratedBody.Contains(TEXT("\telse")));
		}
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}

		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
		if (Expected.bCrlf)
		{
			CHECK(CaseSource.Contains(TEXT("\r\n")));
		}
		else
		{
			CHECK_FALSE(CaseSource.Contains(TEXT("\r")));
		}
	}

	FBranchConditionParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildBranchSource(InvalidName).IsEmpty());
	FBranchConditionParams InvalidBranch = DefaultParams;
	InvalidBranch.Branch = static_cast<EBranchConditionBranch>(4);
	CHECK(Generator.BuildBranchSource(InvalidBranch).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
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
	REQUIRE(Retained.Num() > 0);
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == ExpectedCells[0].Packed);

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/BranchConditionGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\BranchConditionGenerator.as"))));
	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CF-BRANCH-CONDITION-DEPTH-")) == 45);
	for (const FBranchExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		CHECK(Dump.Contains(ExpectedDeclaration(Expected)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		FString AggregateBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
		CHECK(DumpBody == AggregateBody);
	}
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK(Dump.Contains(TEXT("\r\n")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));
	CHECK((Dump.Contains(TEXT("\n{\n")) || Dump.Contains(TEXT("\r\n{\r\n"))));

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("../Hack")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/BranchConditionGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	const FString NestedUnderFile = FPaths::Combine(BlockingFile, TEXT("BranchConditionGenerator.as"));
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(NestedUnderFile, Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

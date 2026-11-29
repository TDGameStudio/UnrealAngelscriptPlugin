#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestForLoopGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"


namespace ForLoopGeneratorTest
{
struct FForLoopExpectedCell
{
	const TCHAR* CaseId = nullptr;
	bool bInit = false;
	bool bCondition = false;
	bool bIncrement = false;
	int32 Limit = 0;
	int32 Packed = 0;
	const TCHAR* EntryName = nullptr;
	const TCHAR* ForHeader = nullptr;
};

constexpr FForLoopExpectedCell ExpectedCells[] = {
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ZERO"), true, true, true, 0, 1010,
		TEXT("EntryLangCfForClausesPresentPresentPresentZero"),
		TEXT("for (Index = InitializeIndex(InitCount); CountCondition(Index, Limit, ConditionCount); CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE"), true, true, true, 1, 1121,
		TEXT("EntryLangCfForClausesPresentPresentPresentOne"),
		TEXT("for (Index = InitializeIndex(InitCount); CountCondition(Index, Limit, ConditionCount); CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-MANY"), true, true, true, 4, 1454,
		TEXT("EntryLangCfForClausesPresentPresentPresentMany"),
		TEXT("for (Index = InitializeIndex(InitCount); CountCondition(Index, Limit, ConditionCount); CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-OMITTED-ZERO"), true, true, false, 0, 1010,
		TEXT("EntryLangCfForClausesPresentPresentOmittedZero"),
		TEXT("for (Index = InitializeIndex(InitCount); CountCondition(Index, Limit, ConditionCount); )")},
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-OMITTED-ONE"), true, true, false, 1, 1120,
		TEXT("EntryLangCfForClausesPresentPresentOmittedOne"),
		TEXT("for (Index = InitializeIndex(InitCount); CountCondition(Index, Limit, ConditionCount); )")},
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-OMITTED-MANY"), true, true, false, 4, 1450,
		TEXT("EntryLangCfForClausesPresentPresentOmittedMany"),
		TEXT("for (Index = InitializeIndex(InitCount); CountCondition(Index, Limit, ConditionCount); )")},
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-OMITTED-PRESENT-ZERO"), true, false, true, 0, 1100,
		TEXT("EntryLangCfForClausesPresentOmittedPresentZero"),
		TEXT("for (Index = InitializeIndex(InitCount); ; CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-OMITTED-PRESENT-ONE"), true, false, true, 1, 1100,
		TEXT("EntryLangCfForClausesPresentOmittedPresentOne"),
		TEXT("for (Index = InitializeIndex(InitCount); ; CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-OMITTED-PRESENT-MANY"), true, false, true, 4, 1403,
		TEXT("EntryLangCfForClausesPresentOmittedPresentMany"),
		TEXT("for (Index = InitializeIndex(InitCount); ; CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-OMITTED-OMITTED-ZERO"), true, false, false, 0, 1100,
		TEXT("EntryLangCfForClausesPresentOmittedOmittedZero"),
		TEXT("for (Index = InitializeIndex(InitCount); ; )")},
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-OMITTED-OMITTED-ONE"), true, false, false, 1, 1100,
		TEXT("EntryLangCfForClausesPresentOmittedOmittedOne"),
		TEXT("for (Index = InitializeIndex(InitCount); ; )")},
	{TEXT("LANG-CF-FOR-CLAUSES-PRESENT-OMITTED-OMITTED-MANY"), true, false, false, 4, 1400,
		TEXT("EntryLangCfForClausesPresentOmittedOmittedMany"),
		TEXT("for (Index = InitializeIndex(InitCount); ; )")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-PRESENT-PRESENT-ZERO"), false, true, true, 0, 10,
		TEXT("EntryLangCfForClausesOmittedPresentPresentZero"),
		TEXT("for (; CountCondition(Index, Limit, ConditionCount); CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-PRESENT-PRESENT-ONE"), false, true, true, 1, 121,
		TEXT("EntryLangCfForClausesOmittedPresentPresentOne"),
		TEXT("for (; CountCondition(Index, Limit, ConditionCount); CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-PRESENT-PRESENT-MANY"), false, true, true, 4, 454,
		TEXT("EntryLangCfForClausesOmittedPresentPresentMany"),
		TEXT("for (; CountCondition(Index, Limit, ConditionCount); CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-PRESENT-OMITTED-ZERO"), false, true, false, 0, 10,
		TEXT("EntryLangCfForClausesOmittedPresentOmittedZero"),
		TEXT("for (; CountCondition(Index, Limit, ConditionCount); )")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-PRESENT-OMITTED-ONE"), false, true, false, 1, 120,
		TEXT("EntryLangCfForClausesOmittedPresentOmittedOne"),
		TEXT("for (; CountCondition(Index, Limit, ConditionCount); )")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-PRESENT-OMITTED-MANY"), false, true, false, 4, 450,
		TEXT("EntryLangCfForClausesOmittedPresentOmittedMany"),
		TEXT("for (; CountCondition(Index, Limit, ConditionCount); )")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-OMITTED-PRESENT-ZERO"), false, false, true, 0, 100,
		TEXT("EntryLangCfForClausesOmittedOmittedPresentZero"),
		TEXT("for (; ; CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-OMITTED-PRESENT-ONE"), false, false, true, 1, 100,
		TEXT("EntryLangCfForClausesOmittedOmittedPresentOne"),
		TEXT("for (; ; CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-OMITTED-PRESENT-MANY"), false, false, true, 4, 403,
		TEXT("EntryLangCfForClausesOmittedOmittedPresentMany"),
		TEXT("for (; ; CountIncrement(Index, IncrementCount))")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-OMITTED-OMITTED-ZERO"), false, false, false, 0, 100,
		TEXT("EntryLangCfForClausesOmittedOmittedOmittedZero"),
		TEXT("for (; ; )")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-OMITTED-OMITTED-ONE"), false, false, false, 1, 100,
		TEXT("EntryLangCfForClausesOmittedOmittedOmittedOne"),
		TEXT("for (; ; )")},
	{TEXT("LANG-CF-FOR-CLAUSES-OMITTED-OMITTED-OMITTED-MANY"), false, false, false, 4, 400,
		TEXT("EntryLangCfForClausesOmittedOmittedOmittedMany"),
		TEXT("for (; ; )")},
};

constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-OMITTED-PRESENT-ONE");

FString ExpectedDeclaration(const FForLoopExpectedCell& Cell)
{
	return FString::Printf(TEXT("int %s()"), Cell.EntryName);
}
}

using AngelscriptTest::Generate::TestSupport::CountOccurrences;
using AngelscriptTest::Generate::TestSupport::ExtractFunction;
using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
using AngelscriptTest::Generate::TestSupport::LoadGold;

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ForLoopGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ForLoopGenerator]")
{
	using ForLoopGeneratorTest::ExpectedCells;
	using ForLoopGeneratorTest::ExpectedDeclaration;
	using ForLoopGeneratorTest::FForLoopExpectedCell;
	using ForLoopGeneratorTest::ProbeCaseId;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FForLoopGenerator;
	using AngelscriptTest::Generate::FForLoopParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;

	FForLoopGenerator ForLoop;
	CHECK(FString(ForLoop.GetProductId()) == FString(TEXT("LANG-CF-FOR-CLAUSES")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangCfForClausesPresentOmittedPresentOne")));

	int32 CaseCount = 0;
	const FString Aggregate = ForLoop.BuildAllSource(CaseCount);
	const FString RepeatAggregate = ForLoop.BuildAllSource(CaseCount);
	const FString Dump = ForLoop.BuildDumpSource();
	const FString OutputFile = AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ForLoopGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ForLoopGenerator dump path=%s cases=24 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = ForLoop.ListCases();
	CHECK(CaseCount == 24);
	REQUIRE(Cases.Num() == 24);
	REQUIRE(Cases.Num() == UE_ARRAY_COUNT(ExpectedCells));

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(ExpectedCells); ++Index)
	{
		const FForLoopExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == FString(Expected.CaseId));
		CHECK(Cases[Index].EntryDeclaration == ExpectedDeclaration(Expected));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Packed);
		CHECK(Cases[Index].ExpectedException.IsEmpty());
		CHECK_FALSE(Cases[Index].bLimitedObservation);
		CHECK(ForLoop.GetExpected(Expected.CaseId) == Expected.Packed);
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
	}
	CHECK(RejectCount == 0);

	const FString OwnedCase = ForLoop.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = ForLoop.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK(OwnedAgain == OwnedCase);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangCfForClausesPresentOmittedPresentOne()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangCfForClausesPresentOmittedPresentOne()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	const FString DefaultSingle = ForLoop.BuildForSource({
		.bInit = true,
		.bCondition = false,
		.bIncrement = true,
		.Limit = 1,
	});
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK(DefaultSingle.Contains(TEXT("int InitializeIndex(int&inout InitCount)")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FForLoopParams ProbeParams;
	ProbeParams.bInit = true;
	ProbeParams.bCondition = false;
	ProbeParams.bIncrement = true;
	ProbeParams.Limit = 1;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = ForLoop.BuildForSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	CHECK(CountOccurrences(Aggregate, TEXT("int InitializeIndex")) == 1);
	CHECK(CountOccurrences(Dump, TEXT("int InitializeIndex")) == 1);
	const FString Gold = LoadGold(TEXT("ForLoopAllSource.as"));
	CHECK(Gold.Len() > 0);
	CHECK(Aggregate == Gold);

	const FString Representative = LoadGold(TEXT("LanguageGenerators/ForLoopGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FForLoopExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(FString::Printf(TEXT("int Limit = %d;"), Expected.Limit)));
		CHECK(GeneratedBody.Contains(Expected.ForHeader));
		CHECK(GeneratedBody.Contains(
			TEXT("return InitCount * 1000 + BodyCount * 100 + ConditionCount * 10 + IncrementCount;")));
		if (!Expected.bCondition)
		{
			CHECK(GeneratedBody.Contains(TEXT("if (Index >= Limit - 1)")));
		}
		else
		{
			CHECK_FALSE(GeneratedBody.Contains(TEXT("if (Index >= Limit - 1)")));
		}
		if (!Expected.bIncrement)
		{
			CHECK(GeneratedBody.Contains(TEXT("++Index;")));
		}
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FForLoopParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(ForLoop.BuildForSource(InvalidName).IsEmpty());
	CHECK(ForLoop.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(ForLoop.BuildCaseSource(TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL")).IsEmpty());
	CHECK(ForLoop.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = ForLoop.ListCases();
	REQUIRE(Retained.Num() > 0);
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = ForLoop.ListCases();
	CHECK(Relisted[0].CaseId == FString(ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == ExpectedCells[0].Packed);

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/ForLoopGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\ForLoopGenerator.as"))));
	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CF-FOR-CLAUSES-")) == 24);
	for (const FForLoopExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), Expected.CaseId)));
		CHECK(Dump.Contains(ExpectedDeclaration(Expected)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		FString AggregateBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
		CHECK(DumpBody == AggregateBody);
	}
	CHECK(ForLoop.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));
	CHECK(Dump.Contains(TEXT("\n{\n")));
	CHECK(Dump.Contains(TEXT("\n\tint Limit = 1;\n")));

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("../Hack")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(TEXT("C:/no-such-root/ForLoopGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	const FString NestedUnderFile = FPaths::Combine(BlockingFile, TEXT("ForLoopGenerator.as"));
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(NestedUnderFile, Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

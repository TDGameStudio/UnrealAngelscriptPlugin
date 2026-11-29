#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestRefDirectionGenerator.h"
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
		FString ParameterNeedle;
		FString ActionNeedle;
		int32 Expected = 1;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-REF-DIRECTION-VALUE-NON_NULL-SAME_TWO_NAMES");

	static FString IndependentParameterNeedle(const TCHAR* Direction)
	{
		if (FCString::Strcmp(Direction, TEXT("IN")) == 0)
		{
			return TEXT("FRefRoot & in Target");
		}
		if (FCString::Strcmp(Direction, TEXT("OUT")) == 0)
		{
			return TEXT("FRefRoot & out Target");
		}
		if (FCString::Strcmp(Direction, TEXT("INOUT")) == 0)
		{
			return TEXT("FRefRoot & inout Target");
		}
		return TEXT("FRefRoot Target");
	}

	static FString IndependentActionNeedle(const TCHAR* Direction, const TCHAR* NullState, const TCHAR* Relation)
	{
		if (FCString::Strcmp(NullState, TEXT("NULL_OUTPUT")) == 0)
		{
			return TEXT("= nullptr;");
		}
		if (FCString::Strcmp(NullState, TEXT("NULL_RETURN")) == 0)
		{
			return TEXT("ReturnNullReference()");
		}
		if (FCString::Strcmp(Relation, TEXT("OUT_REPLACEMENT")) == 0)
		{
			return TEXT("MakeRefRoot(71)");
		}
		if (FCString::Strcmp(Relation, TEXT("INOUT_MUTATION")) == 0)
		{
			return TEXT("MakeRefRoot(72)");
		}
		if (FCString::Strcmp(Relation, TEXT("SELF_ASSIGNMENT")) == 0)
		{
			return FCString::Strcmp(Direction, TEXT("IN")) == 0 ? TEXT("Working = Working;") : TEXT("Target = Target;");
		}
		if (FCString::Strcmp(Relation, TEXT("DISTINCT")) == 0)
		{
			return TEXT("SetValue(62)");
		}
		if (FCString::Strcmp(Relation, TEXT("BASE_DERIVED_VIEWS")) == 0)
		{
			return TEXT("SetValue(63)");
		}
		return TEXT("SetValue(61)");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kDirections[] = {TEXT("VALUE"), TEXT("IN"), TEXT("OUT"), TEXT("INOUT")};
		static const TCHAR* const kNulls[] = {TEXT("NON_NULL"), TEXT("NULL_INPUT"), TEXT("NULL_OUTPUT"), TEXT("NULL_RETURN")};
		static const TCHAR* const kRelations[] = {
			TEXT("SAME_TWO_NAMES"), TEXT("DISTINCT"), TEXT("SELF_ASSIGNMENT"),
			TEXT("BASE_DERIVED_VIEWS"), TEXT("OUT_REPLACEMENT"), TEXT("INOUT_MUTATION")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(96);
		for (int32 Index = 0; Index < 96; ++Index)
		{
			const TCHAR* const Direction = kDirections[Index / 24];
			const TCHAR* const NullState = kNulls[(Index / 6) % 4];
			const TCHAR* const Relation = kRelations[Index % 6];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-REF-DIRECTION-%s-%s-%s"), Direction, NullState, Relation);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.ParameterNeedle = IndependentParameterNeedle(Direction);
			Cell.ActionNeedle = IndependentActionNeedle(Direction, NullState, Relation);
			Cell.Expected = 1;
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.RefDirectionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][RefDirectionGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::ERefDirectionKind;
	using AngelscriptTest::Generate::ERefDirectionNull;
	using AngelscriptTest::Generate::ERefDirectionRelation;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FRefDirectionGenerator;
	using AngelscriptTest::Generate::FRefDirectionParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FRefDirectionGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-REF-DIRECTION"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangRefDirectionValueNonNullSameTwoNames"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("RefDirectionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("RefDirectionGenerator dump path=%s cases=96 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (96));
	REQUIRE((Cases.Num()) == (96));
	REQUIRE((ExpectedCells.Num()) == (96));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/RefDirectionGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		CHECK(Cases[Index].ExpectedException.IsEmpty());
		CHECK(Cases[Index].bLimitedObservation);
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("CaptureDirectionSnapshot")));
		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
		CHECK(CaseSource.Contains(Expected.ParameterNeedle));
		CHECK(CaseSource.Contains(Expected.ActionNeedle));
		CHECK(CaseSource.Contains(TEXT("CaptureDirectionSnapshot")));
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(TEXT("return 1;")));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
	}
	CHECK((RejectCount) == (0));

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (OwnedCase));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangRefDirectionValueNonNullSameTwoNames()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangRefDirectionValueNonNullSameTwoNames()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));
	CHECK((CountOccurrences(Aggregate, TEXT("int ReferenceIdentity"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("FRefRoot ReturnNullReference"))) == (1));

	FRefDirectionParams DefaultParams;
	const FString DefaultSingle = Generator.BuildReferenceDirectionSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));
	FRefDirectionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildReferenceDirectionSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildReferenceDirectionSource(ProbeParams).IsEmpty());
	DefaultParams.Direction = static_cast<ERefDirectionKind>(4);
	CHECK(Generator.BuildReferenceDirectionSource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (1));

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/RefDirectionGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\RefDirectionGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-REF-DIRECTION-"))) == (96));
	for (const FExpectedCell& Expected : ExpectedCells)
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
		TEXT("C:/no-such-root/RefDirectionGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("RefDirectionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

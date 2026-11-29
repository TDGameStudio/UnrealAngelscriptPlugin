#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpComparisonReferenceGenerator.h"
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
		FString Glyph;
		FString RelationNeedle;
		int32 Expected = 0;
		bool bReject = false;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-COMPARISON-REFERENCE-EQUAL-SAME_NON_NULL-LEFT_RIGHT");
	static constexpr const TCHAR* ZeroCaseId =
		TEXT("LANG-OP-COMPARISON-REFERENCE-EQUAL-DIFFERENT_NON_NULL-LEFT_RIGHT");
	static constexpr const TCHAR* ForeignCaseId =
		TEXT("LANG-OP-LOGICAL-NOT-MUTABLE_LVALUE-FALSE");

	static bool IndependentOrdering(const TCHAR* Operator)
	{
		return FCString::Strcmp(Operator, TEXT("LESS")) == 0
			|| FCString::Strcmp(Operator, TEXT("LESS_EQUAL")) == 0
			|| FCString::Strcmp(Operator, TEXT("GREATER")) == 0
			|| FCString::Strcmp(Operator, TEXT("GREATER_EQUAL")) == 0;
	}

	static bool IndependentEqual(const TCHAR* Relation)
	{
		return FCString::Strcmp(Relation, TEXT("SAME_NON_NULL")) == 0
			|| FCString::Strcmp(Relation, TEXT("BOTH_NULL")) == 0
			|| FCString::Strcmp(Relation, TEXT("DERIVED_BASE_SAME")) == 0
			|| FCString::Strcmp(Relation, TEXT("CONST_SAME")) == 0;
	}

	static FString IndependentGlyph(const TCHAR* Operator)
	{
		if (FCString::Strcmp(Operator, TEXT("LESS")) == 0)
		{
			return TEXT("<");
		}
		if (FCString::Strcmp(Operator, TEXT("LESS_EQUAL")) == 0)
		{
			return TEXT("<=");
		}
		if (FCString::Strcmp(Operator, TEXT("GREATER")) == 0)
		{
			return TEXT(">");
		}
		if (FCString::Strcmp(Operator, TEXT("GREATER_EQUAL")) == 0)
		{
			return TEXT(">=");
		}
		if (FCString::Strcmp(Operator, TEXT("NOT_EQUAL")) == 0)
		{
			return TEXT("!=");
		}
		return TEXT("==");
	}

	static FString IndependentRelationNeedle(const TCHAR* Relation)
	{
		if (FCString::Strcmp(Relation, TEXT("SAME_NON_NULL")) == 0)
		{
			return TEXT("FComparisonReferenceRoot Right = Left;");
		}
		if (FCString::Strcmp(Relation, TEXT("DIFFERENT_NON_NULL")) == 0)
		{
			return TEXT("FComparisonReferenceRoot Right = MakeComparisonRoot();");
		}
		if (FCString::Strcmp(Relation, TEXT("LEFT_NULL")) == 0)
		{
			return TEXT("FComparisonReferenceRoot Left = nullptr;");
		}
		if (FCString::Strcmp(Relation, TEXT("RIGHT_NULL")) == 0)
		{
			return TEXT("FComparisonReferenceRoot Right = nullptr;");
		}
		if (FCString::Strcmp(Relation, TEXT("BOTH_NULL")) == 0)
		{
			return TEXT("FComparisonReferenceRoot Left = nullptr;");
		}
		if (FCString::Strcmp(Relation, TEXT("DERIVED_BASE_SAME")) == 0)
		{
			return TEXT("MakeComparisonDerivedAsRoot()");
		}
		if (FCString::Strcmp(Relation, TEXT("SIBLING_DIFFERENT")) == 0)
		{
			return TEXT("MakeComparisonSiblingAsRoot()");
		}
		return TEXT("const FComparisonReferenceRoot Left = Mutable;");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kOperators[] = {
			TEXT("LESS"), TEXT("LESS_EQUAL"), TEXT("GREATER"), TEXT("GREATER_EQUAL"), TEXT("EQUAL"), TEXT("NOT_EQUAL")};
		static const TCHAR* const kRelations[] = {
			TEXT("SAME_NON_NULL"), TEXT("DIFFERENT_NON_NULL"), TEXT("LEFT_NULL"), TEXT("RIGHT_NULL"),
			TEXT("BOTH_NULL"), TEXT("DERIVED_BASE_SAME"), TEXT("SIBLING_DIFFERENT"), TEXT("CONST_SAME")};
		static const TCHAR* const kOrders[] = {TEXT("LEFT_RIGHT"), TEXT("RIGHT_LEFT")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(96);
		for (int32 Index = 0; Index < 96; ++Index)
		{
			const TCHAR* const Operator = kOperators[Index / 16];
			const TCHAR* const Relation = kRelations[(Index / 2) % 8];
			const TCHAR* const Order = kOrders[Index % 2];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-COMPARISON-REFERENCE-%s-%s-%s"), Operator, Relation, Order);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Glyph = IndependentGlyph(Operator);
			Cell.RelationNeedle = IndependentRelationNeedle(Relation);
			Cell.bReject = IndependentOrdering(Operator);
			if (Cell.bReject)
			{
				Cell.Expected = 0;
			}
			else if (FCString::Strcmp(Operator, TEXT("EQUAL")) == 0)
			{
				Cell.Expected = IndependentEqual(Relation) ? 1 : 0;
			}
			else
			{
				Cell.Expected = IndependentEqual(Relation) ? 0 : 1;
			}
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpComparisonReferenceGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpComparisonReferenceGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpComparisonReferenceOperator;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpComparisonReferenceGenerator;
	using AngelscriptTest::Generate::FOpComparisonReferenceParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpComparisonReferenceGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-COMPARISON-REFERENCE"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpComparisonReferenceEqualSameNonNullLeftRight"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpComparisonReferenceGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpComparisonReferenceGenerator dump path=%s cases=96 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (32));
	REQUIRE((Cases.Num()) == (96));
	REQUIRE((ExpectedCells.Num()) == (96));
	REQUIRE((RejectIds.Num()) == (64));

	int32 RejectCount = 0;
	int32 ZeroCount = 0;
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
			CHECK(RejectSource.Contains(Expected.Glyph));
			CHECK(RejectSource.Contains(TEXT("REFERENCE_COMPARE_CAUSE")));
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			if (Expected.Expected == 0)
			{
				++ZeroCount;
			}
		}
	}
	CHECK((RejectCount) == (64));
	CHECK(ZeroCount > 0);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (OwnedCase));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangOpComparisonReferenceEqualSameNonNullLeftRight()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangOpComparisonReferenceEqualSameNonNullLeftRight()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangOpComparisonReferenceLess")));
	CHECK((CountOccurrences(Aggregate, TEXT("FComparisonReferenceRoot TraceReferenceOperand"))) == (1));

	FOpComparisonReferenceParams DefaultParams;
	const FString DefaultSingle = Generator.BuildReferenceComparisonSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	FOpComparisonReferenceParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildReferenceComparisonSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildReferenceComparisonSource(ProbeParams).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpComparisonReferenceGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Glyph));
		CHECK(GeneratedBody.Contains(Expected.RelationNeedle));
		CHECK(GeneratedBody.Contains(TEXT("REFERENCE_COMPARE_CAUSE")));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FOpComparisonReferenceParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildReferenceComparisonSource(InvalidName).IsEmpty());
	FOpComparisonReferenceParams InvalidEnum = DefaultParams;
	InvalidEnum.Operator = static_cast<EOpComparisonReferenceOperator>(6);
	CHECK(Generator.BuildReferenceComparisonSource(InvalidEnum).IsEmpty());
	FOpComparisonReferenceParams RejectParams = DefaultParams;
	RejectParams.Operator = EOpComparisonReferenceOperator::Less;
	CHECK(Generator.BuildReferenceComparisonSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK((Generator.GetExpected(ZeroCaseId)) == (0));
	bool bFoundZeroCase = false;
	for (int32 Index = 0; Index < Cases.Num(); ++Index)
	{
		if (Cases[Index].CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (0));
		}
	}
	CHECK(bFoundZeroCase);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-COMPARISON-REFERENCE-"))) == (96));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (64));
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		if (!Expected.bReject)
		{
			FString AggregateBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
			CHECK((DumpBody) == (AggregateBody));
		}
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
		TEXT("C:/no-such-root/OpComparisonReferenceGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpComparisonReferenceGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

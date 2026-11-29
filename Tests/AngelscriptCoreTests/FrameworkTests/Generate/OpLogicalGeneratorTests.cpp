#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpLogicalGenerator.h"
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
		FString ContextNeedle;
		FString SourceNeedle;
		int32 Expected = 0;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-LOGICAL-ASSIGNMENT-AND-BOOL_LITERAL-FALSE_FALSE");
	static constexpr const TCHAR* ZeroCaseId =
		TEXT("LANG-OP-LOGICAL-ASSIGNMENT-AND-BOOL_LITERAL-FALSE_FALSE");
	static constexpr const TCHAR* ForeignCaseId =
		TEXT("LANG-OP-LOGICAL-NOT-MUTABLE_LVALUE-FALSE");

	static bool IndependentLeft(const TCHAR* Truth)
	{
		return FCString::Strcmp(Truth, TEXT("TRUE_FALSE")) == 0
			|| FCString::Strcmp(Truth, TEXT("TRUE_TRUE")) == 0;
	}

	static bool IndependentRight(const TCHAR* Truth)
	{
		return FCString::Strcmp(Truth, TEXT("FALSE_TRUE")) == 0
			|| FCString::Strcmp(Truth, TEXT("TRUE_TRUE")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Operator, const TCHAR* Truth)
	{
		const bool bLeft = IndependentLeft(Truth);
		const bool bRight = IndependentRight(Truth);
		if (FCString::Strcmp(Operator, TEXT("AND")) == 0)
		{
			return (bLeft && bRight) ? 1 : 0;
		}
		if (FCString::Strcmp(Operator, TEXT("OR")) == 0)
		{
			return (bLeft || bRight) ? 1 : 0;
		}
		return (bLeft != bRight) ? 1 : 0;
	}

	static FString IndependentGlyph(const TCHAR* Operator)
	{
		if (FCString::Strcmp(Operator, TEXT("OR")) == 0)
		{
			return TEXT("||");
		}
		if (FCString::Strcmp(Operator, TEXT("XOR")) == 0)
		{
			return TEXT("^^");
		}
		return TEXT("&&");
	}

	static FString IndependentContextNeedle(const TCHAR* Context)
	{
		if (FCString::Strcmp(Context, TEXT("RETURN")) == 0)
		{
			return TEXT("return (");
		}
		if (FCString::Strcmp(Context, TEXT("CONDITION")) == 0)
		{
			return TEXT("if (");
		}
		if (FCString::Strcmp(Context, TEXT("ARGUMENT")) == 0)
		{
			return TEXT("ConsumeLogical(");
		}
		return TEXT("bool Result = ");
	}

	static FString IndependentSourceNeedle(const TCHAR* Source)
	{
		if (FCString::Strcmp(Source, TEXT("BOOL_LVALUE")) == 0)
		{
			return TEXT("bool LeftValue = ");
		}
		if (FCString::Strcmp(Source, TEXT("COMPARISON")) == 0)
		{
			return TEXT("int LeftNumber = ");
		}
		if (FCString::Strcmp(Source, TEXT("CONVERSION_OPERATOR")) == 0)
		{
			return TEXT("FLogicalConversionValue LeftValue(");
		}
		return TEXT("TraceLogicalOperand(1, ");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kContexts[] = {
			TEXT("ASSIGNMENT"), TEXT("RETURN"), TEXT("CONDITION"), TEXT("ARGUMENT")};
		static const TCHAR* const kOperators[] = {TEXT("AND"), TEXT("OR"), TEXT("XOR")};
		static const TCHAR* const kSources[] = {
			TEXT("BOOL_LITERAL"), TEXT("BOOL_LVALUE"), TEXT("COMPARISON"), TEXT("CONVERSION_OPERATOR")};
		static const TCHAR* const kTruths[] = {
			TEXT("FALSE_FALSE"), TEXT("FALSE_TRUE"), TEXT("TRUE_FALSE"), TEXT("TRUE_TRUE")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(192);
		for (int32 Index = 0; Index < 192; ++Index)
		{
			const TCHAR* const Context = kContexts[Index / 48];
			const TCHAR* const Operator = kOperators[(Index / 16) % 3];
			const TCHAR* const Source = kSources[(Index / 4) % 4];
			const TCHAR* const Truth = kTruths[Index % 4];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-LOGICAL-%s-%s-%s-%s"), Context, Operator, Source, Truth);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Glyph = IndependentGlyph(Operator);
			Cell.ContextNeedle = IndependentContextNeedle(Context);
			Cell.SourceNeedle = IndependentSourceNeedle(Source);
			Cell.Expected = IndependentExpected(Operator, Truth);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpLogicalGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpLogicalGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpLogicalContext;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpLogicalGenerator;
	using AngelscriptTest::Generate::FOpLogicalParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpLogicalGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-LOGICAL"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpLogicalAssignmentAndBoolLiteralFalseFalse"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpLogicalGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpLogicalGenerator dump path=%s cases=192 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (192));
	REQUIRE((Cases.Num()) == (192));
	CHECK((RepeatAggregate) == (Aggregate));

	int32 ZeroCount = 0;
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
		if (Expected.Expected == 0)
		{
			++ZeroCount;
		}
	}
	CHECK(ZeroCount > 0);
	CHECK((CountOccurrences(Aggregate, TEXT("struct FLogicalConversionValue"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("bool ConsumeLogical(bool Value)"))) == (1));

	FOpLogicalParams DefaultParams;
	CHECK(Generator.BuildLogicalSource(DefaultParams).Contains(TEXT("int Entry()")));
	FOpLogicalParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildLogicalSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpLogicalGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Glyph));
		CHECK(GeneratedBody.Contains(Expected.ContextNeedle));
		CHECK(GeneratedBody.Contains(Expected.SourceNeedle));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FOpLogicalParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildLogicalSource(InvalidName).IsEmpty());
	FOpLogicalParams InvalidEnum = DefaultParams;
	InvalidEnum.Context = static_cast<EOpLogicalContext>(4);
	CHECK(Generator.BuildLogicalSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK((Generator.GetExpected(ZeroCaseId)) == (0));
	bool bFoundZero = false;
	for (int32 Index = 0; Index < Cases.Num(); ++Index)
	{
		if (Cases[Index].CaseId == ZeroCaseId)
		{
			bFoundZero = true;
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (0));
		}
	}
	CHECK(bFoundZero);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-LOGICAL-"))) == (192));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpLogicalGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpLogicalGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

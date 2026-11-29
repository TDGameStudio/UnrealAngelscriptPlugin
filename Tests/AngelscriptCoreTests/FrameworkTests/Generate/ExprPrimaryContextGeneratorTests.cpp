#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestExprPrimaryContextGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ExprPrimaryContextGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-EXPR-PRIMARY-CONTEXT-INITIALIZER-INT_LITERAL");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static const TCHAR* ContextToken(const int32 Context)
{
	static const TCHAR* const kTokens[] = {
		TEXT("INITIALIZER"), TEXT("ASSIGNMENT_RHS"), TEXT("ASSIGNMENT_LHS"), TEXT("ARGUMENT"),
		TEXT("RETURN"), TEXT("CONDITION"), TEXT("LOOP_CLAUSE"), TEXT("SWITCH_SELECTOR"),
		TEXT("INDEX"), TEXT("PROPERTY_ACCESSOR")};
	return kTokens[Context];
}

static const TCHAR* PrimaryToken(const int32 Primary)
{
	static const TCHAR* const kTokens[] = {
		TEXT("INT_LITERAL"), TEXT("BOOL_LITERAL"), TEXT("ENUM_LITERAL"), TEXT("NULL_LITERAL"),
		TEXT("LOCAL_IDENTIFIER"), TEXT("CONST_IDENTIFIER"), TEXT("REFERENCE_IDENTIFIER"),
		TEXT("SCOPED_CONSTANT"), TEXT("SCOPED_ENUM"), TEXT("PARENTHESIZED_SCALAR"),
		TEXT("PARENTHESIZED_LVALUE"), TEXT("GLOBAL_FUNCTION_CALL"), TEXT("METHOD_CALL"),
		TEXT("VALUE_CONSTRUCTOR"), TEXT("REFERENCE_CONSTRUCTOR"), TEXT("MEMBER_FIELD"),
		TEXT("VIRTUAL_PROPERTY"), TEXT("INDEXED_PROPERTY"), TEXT("EXPLICIT_NUMERIC_CAST"),
		TEXT("OBJECT_CAST"), TEXT("BASE_CAST"), TEXT("DERIVED_CAST")};
	return kTokens[Primary];
}

static const TCHAR* PrimaryExpression(const int32 Primary)
{
	static const TCHAR* const kExprs[] = {
		TEXT("41"), TEXT("true"), TEXT("EPrimaryValue::FortyOne"), TEXT("nullptr"),
		TEXT("LocalValue"), TEXT("ConstValue"), TEXT("Object"),
		TEXT("PrimaryScope::ScopedValue"), TEXT("PrimaryScope::ScopedFortyOne"),
		TEXT("(LocalValue + 0)"), TEXT("(LocalValue)"), TEXT("MakePrimaryInt()"),
		TEXT("Object.GetValue()"), TEXT("FPrimaryValue(41)"), TEXT("MakeRefRoot(41)"),
		TEXT("ValueObject.Value"), TEXT("Object.GetVirtualValue()"), TEXT("Object.GetItem(0)"),
		TEXT("int(41.75f)"), TEXT("RootObject.opCast()"), TEXT("DerivedObject.opImplCast()"),
		TEXT("BaseView.opCast()")};
	return kExprs[Primary];
}

static bool IndependentAssignable(const int32 Primary)
{
	return Primary == 4 || Primary == 6 || Primary == 10 || Primary == 15;
}

static bool IndependentIntegral(const int32 Primary)
{
	return !(Primary == 1 || Primary == 3 || Primary == 6 || Primary == 13 || Primary == 14
		|| Primary == 19 || Primary == 20 || Primary == 21);
}

static bool IndependentIntFamily(const int32 Primary)
{
	return Primary == 0 || Primary == 4 || Primary == 5 || Primary == 7 || Primary == 9
		|| Primary == 10 || Primary == 11 || Primary == 12 || Primary == 15 || Primary == 16
		|| Primary == 17 || Primary == 18;
}

static bool IndependentReject(const int32 Context, const int32 Primary)
{
	if (Context == 2)
	{
		return !IndependentAssignable(Primary);
	}
	if (Context == 7)
	{
		return !IndependentIntegral(Primary);
	}
	if (Context == 8 || Context == 9)
	{
		return !IndependentIntFamily(Primary);
	}
	return false;
}

static FString IndependentNeedle(const int32 Context, const int32 Primary)
{
	const TCHAR* const Expression = PrimaryExpression(Primary);
	if (Context == 0 || Context == 1)
	{
		return FString::Printf(TEXT("Result = %s;"), Expression);
	}
	if (Context == 2)
	{
		if (Primary == 3 || Primary == 13)
		{
			return TEXT("1 = 2;");
		}
		return FString::Printf(TEXT("%s = "), Expression);
	}
	if (Context == 3)
	{
		return FString::Printf(TEXT("ObservePrimary(%s)"), Expression);
	}
	if (Context == 4)
	{
		return FString::Printf(TEXT("return %s;"), Expression);
	}
	if (Context == 5)
	{
		return FString::Printf(TEXT("if (ObservePrimary(%s) == 1)"), Expression);
	}
	if (Context == 6)
	{
		return FString::Printf(TEXT("ObservePrimary(%s) == 1"), Expression);
	}
	if (Context == 7)
	{
		return FString::Printf(TEXT("switch (%s)"), Expression);
	}
	if (Context == 8)
	{
		return FString::Printf(TEXT("GetItem(%s)"), Expression);
	}
	return FString::Printf(TEXT("SetVirtualValue(%s)"), Expression);
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	TArray<FExpectedCell> Cells;
	Cells.SetNum(220);
	for (int32 Index = 0; Index < 220; ++Index)
	{
		const int32 Context = Index / 22;
		const int32 Primary = Index % 22;
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-EXPR-PRIMARY-CONTEXT-%s-%s"),
			ContextToken(Context),
			PrimaryToken(Primary));
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = IndependentNeedle(Context, Primary);
		Cell.bReject = IndependentReject(Context, Primary);
		Cell.Expected = Cell.bReject ? 0 : 1;
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ExprPrimaryContextGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ExprPrimaryContextGenerator]")
{
	using namespace ExprPrimaryContextGeneratorTestHelpers;

	using AngelscriptTest::Generate::EExprPrimaryContext;
	using AngelscriptTest::Generate::EExprPrimaryKind;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FExprPrimaryContextGenerator;
	using AngelscriptTest::Generate::FExprPrimaryContextParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FExprPrimaryContextGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-EXPR-PRIMARY-CONTEXT")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangExprPrimaryContextInitializerIntLiteral")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ExprPrimaryContextGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ExprPrimaryContextGenerator dump path=%s cases=220 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 174);
	REQUIRE(Cases.Num() == 220);
	CHECK(RejectIds.Num() == 46);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ExprPrimaryContextGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK(Cases[Index].EntryDeclaration == FString());
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == 1);
			CHECK(Generator.GetExpected(Expected.CaseId) == 1);
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
			CHECK(CaseSource.Contains(Expected.Needle));
			if (Expected.CaseId.Contains(TEXT("-RETURN-")) == false)
			{
				CHECK(GeneratedBody.Contains(Expected.Needle));
			}
		}
		if (Representative.Contains(Expected.EntryName))
		{
			const FString CaseSource = Expected.bReject
				? Generator.BuildRejectSource(Expected.CaseId)
				: Generator.BuildCaseSource(Expected.CaseId);
			FString GeneratedBody;
			CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}
	CHECK(RejectCount == 46);
	CHECK(CountOccurrences(Aggregate, TEXT("enum EPrimaryValue")) == 1);

	FExprPrimaryContextParams DefaultParams;
	CHECK(Generator.BuildPrimaryExpressionSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildPrimaryExpressionSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildPrimaryExpressionSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Primary = static_cast<EExprPrimaryKind>(22);
	CHECK(Generator.BuildPrimaryExpressionSource(DefaultParams).IsEmpty());
	FExprPrimaryContextParams RejectParams;
	RejectParams.Context = EExprPrimaryContext::AssignmentLhs;
	RejectParams.Primary = EExprPrimaryKind::IntLiteral;
	CHECK(Generator.BuildPrimaryExpressionSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-EXPR-PRIMARY-CONTEXT-")) == 220);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 46);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ExprPrimaryContextGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ExprPrimaryContextGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

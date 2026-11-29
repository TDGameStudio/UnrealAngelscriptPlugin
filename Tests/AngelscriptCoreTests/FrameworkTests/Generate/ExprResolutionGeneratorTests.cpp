#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestExprResolutionGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ExprResolutionGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-EXPR-RESOLUTION-INITIALIZER-IDENTIFIER-EXACT");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static const TCHAR* ContextToken(const int32 Context)
{
	static const TCHAR* const kTokens[] = {
		TEXT("INITIALIZER"), TEXT("ASSIGNMENT"), TEXT("ARGUMENT"), TEXT("RETURN"),
		TEXT("CONDITION"), TEXT("INDEX"), TEXT("MEMBER_RECEIVER")};
	return kTokens[Context];
}

static const TCHAR* ShapeToken(const int32 Shape)
{
	static const TCHAR* const kTokens[] = {
		TEXT("IDENTIFIER"), TEXT("CALL"), TEXT("MEMBER"), TEXT("SCOPED_NAME")};
	return kTokens[Shape];
}

static const TCHAR* StateToken(const int32 State)
{
	static const TCHAR* const kTokens[] = {
		TEXT("EXACT"), TEXT("NAMESPACE_QUALIFIED"), TEXT("OVERLOAD"), TEXT("CONVERSION"),
		TEXT("MISSING"), TEXT("AMBIGUOUS"), TEXT("INACCESSIBLE"), TEXT("WRONG_TYPE")};
	return kTokens[State];
}

static const TCHAR* IndependentNeedle(const int32 Shape, const int32 State)
{
	if (State == 0)
	{
		static const TCHAR* const kExact[] = {
			TEXT("ExactIdentifier"), TEXT("ResolveExactCall()"), TEXT("ResolutionOwner.ExactMember"),
			TEXT("ResolutionExact::ExactScoped")};
		return kExact[Shape];
	}
	if (State == 1)
	{
		static const TCHAR* const kNs[] = {
			TEXT("ResolutionQualified::QualifiedIdentifier"), TEXT("ResolutionQualified::ResolveCall()"),
			TEXT("QualifiedOwner.QualifiedMember"), TEXT("ResolutionOuter::ResolutionInner::QualifiedScoped")};
		return kNs[Shape];
	}
	if (State == 2)
	{
		static const TCHAR* const kOver[] = {
			TEXT("OverloadIdentifier"), TEXT("ResolveCallOverload(7)"),
			TEXT("ResolutionOwner.ResolveMemberOverload(7)"), TEXT("ResolutionOverload::Resolve(7)")};
		return kOver[Shape];
	}
	if (State == 3)
	{
		static const TCHAR* const kConv[] = {
			TEXT("ConversionIdentifier"), TEXT("ResolveCallConversion(int8(7))"),
			TEXT("ResolutionOwner.ResolveMemberConversion(int8(7))"), TEXT("ResolutionConversion::Resolve(int8(7))")};
		return kConv[Shape];
	}
	if (State == 4)
	{
		static const TCHAR* const kMiss[] = {
			TEXT("MissingIdentifier"), TEXT("MissingCall()"), TEXT("MissingMember"), TEXT("MissingScoped")};
		return kMiss[Shape];
	}
	if (State == 5)
	{
		static const TCHAR* const kAmb[] = {
			TEXT("AmbiguousIdentifier()"), TEXT("ResolveAmbiguousCall(nullptr)"),
			TEXT("ResolveAmbiguousMember(nullptr)"), TEXT("ResolutionAmbiguous::Resolve(nullptr)")};
		return kAmb[Shape];
	}
	if (State == 6)
	{
		static const TCHAR* const kHid[] = {
			TEXT("HiddenIdentifier"), TEXT("HiddenCall()"), TEXT("HiddenMember"), TEXT("HiddenScoped")};
		return kHid[Shape];
	}
	static const TCHAR* const kWrong[] = {
		TEXT("WrongIdentifier"), TEXT("ResolveWrongCall()"), TEXT("WrongMember"), TEXT("ResolutionWrong::Resolve()")};
	return kWrong[Shape];
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	TArray<FExpectedCell> Cells;
	Cells.SetNum(224);
	for (int32 Index = 0; Index < 224; ++Index)
	{
		const int32 Context = Index / 32;
		const int32 Shape = (Index / 8) % 4;
		const int32 State = Index % 8;
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-EXPR-RESOLUTION-%s-%s-%s"),
			ContextToken(Context),
			ShapeToken(Shape),
			StateToken(State));
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.Needle = IndependentNeedle(Shape, State);
		Cell.bReject = State >= 4;
		Cell.Expected = Cell.bReject ? 0 : ((State + 1) * 100 + (Shape + 1));
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ExprResolutionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ExprResolutionGenerator]")
{
	using namespace ExprResolutionGeneratorTestHelpers;

	using AngelscriptTest::Generate::EExprResolutionContext;
	using AngelscriptTest::Generate::EExprResolutionShape;
	using AngelscriptTest::Generate::EExprResolutionState;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FExprResolutionGenerator;
	using AngelscriptTest::Generate::FExprResolutionParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FExprResolutionGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-EXPR-RESOLUTION")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangExprResolutionInitializerIdentifierExact")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ExprResolutionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ExprResolutionGenerator dump path=%s cases=224 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 112);
	REQUIRE(Cases.Num() == 224);
	CHECK(RejectIds.Num() == 112);
	CHECK(RepeatAggregate == Aggregate);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ExprResolutionGenerator/RepresentativeSources.as"));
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
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
			CHECK(CaseSource.Contains(Expected.Needle));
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
	CHECK(RejectCount == 112);
	CHECK(CountOccurrences(Aggregate, TEXT("struct FNativeCaseValue")) == 1);

	FExprResolutionParams DefaultParams;
	CHECK(Generator.BuildExpressionResolutionSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildExpressionResolutionSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildExpressionResolutionSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.State = static_cast<EExprResolutionState>(8);
	CHECK(Generator.BuildExpressionResolutionSource(DefaultParams).IsEmpty());
	FExprResolutionParams RejectParams;
	RejectParams.State = EExprResolutionState::Missing;
	CHECK(Generator.BuildExpressionResolutionSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-EXPR-RESOLUTION-")) == 224);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 112);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ExprResolutionGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ExprResolutionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

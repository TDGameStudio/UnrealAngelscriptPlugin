#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestDeclCollisionGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace DeclCollisionGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-DECL-COLLISION-LEFT_THEN_RIGHT-SAME-FUNCTION_OVERLOAD");

static bool IndependentProperty(const TCHAR* Pair)
{
	return FCString::Strcmp(Pair, TEXT("METHOD_PROPERTY")) == 0
		|| FCString::Strcmp(Pair, TEXT("FIELD_PROPERTY")) == 0
		|| FCString::Strcmp(Pair, TEXT("PROPERTY_GET_SET")) == 0
		|| FCString::Strcmp(Pair, TEXT("PROPERTY_DUPLICATE_GET")) == 0
		|| FCString::Strcmp(Pair, TEXT("PROPERTY_DUPLICATE_SET")) == 0;
}

static bool IndependentLegalSameOwner(const TCHAR* Pair)
{
	return FCString::Strcmp(Pair, TEXT("FUNCTION_OVERLOAD")) == 0
		|| FCString::Strcmp(Pair, TEXT("METHOD_OVERLOAD")) == 0;
}

static bool IndependentShouldCompile(const TCHAR* Relation, const TCHAR* Pair)
{
	return !IndependentProperty(Pair)
		&& (FCString::Strcmp(Relation, TEXT("SAME")) != 0 || IndependentLegalSameOwner(Pair));
}

static FString IndependentNeedle(const TCHAR* Pair)
{
	if (FCString::Strcmp(Pair, TEXT("PROPERTY_DUPLICATE_SET")) == 0)
	{
		return TEXT("\tset");
	}
	if (IndependentProperty(Pair))
	{
		return TEXT("\tget");
	}
	if (FCString::Strcmp(Pair, TEXT("FUNCTION_OVERLOAD")) == 0
		|| FCString::Strcmp(Pair, TEXT("FUNCTION_DUPLICATE")) == 0
		|| FCString::Strcmp(Pair, TEXT("FUNCTION_TYPE")) == 0
		|| FCString::Strcmp(Pair, TEXT("FUNCTION_ENUM")) == 0)
	{
		return TEXT("return 11;");
	}
	if (FCString::Strcmp(Pair, TEXT("TYPE_DUPLICATE")) == 0 || FCString::Strcmp(Pair, TEXT("TYPE_ENUM")) == 0)
	{
		return TEXT("int Value = 13;");
	}
	if (FCString::Strcmp(Pair, TEXT("ENUM_DUPLICATE")) == 0)
	{
		return TEXT("ClashValue = 14");
	}
	if (FCString::Strcmp(Pair, TEXT("FIELD_DUPLICATE")) == 0)
	{
		return TEXT("int Clash = 23;");
	}
	return TEXT("return 21;");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kOrders[] = {TEXT("LEFT_THEN_RIGHT"), TEXT("RIGHT_THEN_LEFT")};
	static const TCHAR* const kRelations[] = {TEXT("SAME"), TEXT("DIFFERENT"), TEXT("NESTED")};
	static const TCHAR* const kPairs[] = {
		TEXT("FUNCTION_OVERLOAD"), TEXT("FUNCTION_DUPLICATE"), TEXT("FUNCTION_TYPE"), TEXT("FUNCTION_ENUM"),
		TEXT("TYPE_DUPLICATE"), TEXT("TYPE_ENUM"), TEXT("ENUM_DUPLICATE"), TEXT("METHOD_OVERLOAD"),
		TEXT("METHOD_DUPLICATE"), TEXT("METHOD_FIELD"), TEXT("METHOD_PROPERTY"), TEXT("FIELD_DUPLICATE"),
		TEXT("FIELD_PROPERTY"), TEXT("PROPERTY_GET_SET"), TEXT("PROPERTY_DUPLICATE_GET"),
		TEXT("PROPERTY_DUPLICATE_SET")};
	TArray<FExpectedCell> Cells;
	Cells.SetNum(96);
	for (int32 Index = 0; Index < 96; ++Index)
	{
		const TCHAR* const Order = kOrders[Index / 48];
		const TCHAR* const Relation = kRelations[(Index / 16) % 3];
		const TCHAR* const Pair = kPairs[Index % 16];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-DECL-COLLISION-%s-%s-%s"), Order, Relation, Pair);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = !IndependentShouldCompile(Relation, Pair);
		Cell.Expected = Cell.bReject ? 0 : 71;
		Cell.Needle = IndependentNeedle(Pair);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.DeclCollisionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][DeclCollisionGenerator]")
{
	using namespace DeclCollisionGeneratorTestHelpers;

	using AngelscriptTest::Generate::EDeclCollisionOrder;
	using AngelscriptTest::Generate::EDeclCollisionPair;
	using AngelscriptTest::Generate::EDeclCollisionRelation;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FDeclCollisionGenerator;
	using AngelscriptTest::Generate::FDeclCollisionParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FDeclCollisionGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-DECL-COLLISION")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangDeclCollisionLeftThenRightSameFunctionOverload")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("DeclCollisionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("DeclCollisionGenerator dump path=%s cases=96 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 48);
	REQUIRE(Cases.Num() == 96);
	CHECK(RejectIds.Num() == 48);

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
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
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
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == 71);
			CHECK(Generator.GetExpected(Expected.CaseId) == 71);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
	}
	CHECK(RejectCount == 48);

	CHECK(Generator.BuildCaseSource(ProbeCaseId) == Generator.BuildCaseSource(ProbeCaseId));
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangDeclCollisionLeftThenRightSameFunctionOverload()")));
	CHECK(CountOccurrences(Aggregate, TEXT("return 71;")) == 48);
	CHECK(Aggregate.Contains(TEXT("namespace CollisionLeftThenRightSameFunctionOverload")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FDeclCollisionParams DefaultParams;
	CHECK(Generator.BuildCollisionSource(DefaultParams).Contains(TEXT("int Entry()")));
	FDeclCollisionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildCollisionSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildCollisionSource(ProbeParams).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/DeclCollisionGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
		CHECK(CaseSource.Contains(Expected.Needle));
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FDeclCollisionParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildCollisionSource(InvalidName).IsEmpty());
	FDeclCollisionParams InvalidEnum = DefaultParams;
	InvalidEnum.Pair = static_cast<EDeclCollisionPair>(16);
	CHECK(Generator.BuildCollisionSource(InvalidEnum).IsEmpty());
	FDeclCollisionParams RejectParams = DefaultParams;
	RejectParams.Pair = EDeclCollisionPair::FunctionDuplicate;
	CHECK(Generator.BuildCollisionSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-INH-ACCESS-DEFAULT-FIELD-OWNER")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == 71);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-DECL-COLLISION-")) == 96);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 48);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/DeclCollisionGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("DeclCollisionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

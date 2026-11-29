#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestCtorKindCallGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace CtorKindCallGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId =
	TEXT("LANG-CTOR-KIND-CALL-LOCAL-IMPLICIT_DEFAULT-SCRIPT_VALUE");
static constexpr const TCHAR* ZeroCaseId =
	TEXT("LANG-CTOR-KIND-CALL-LOCAL-IMPLICIT_DEFAULT-SCRIPT_VALUE");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-CONDITION-IF-BOOL_LITERAL-TRUE");

static bool IndependentReject(const TCHAR* Call, const TCHAR* Kind, const TCHAR* Object)
{
	if (FCString::Strcmp(Call, TEXT("BASE_CALL")) != 0)
	{
		return false;
	}
	return FCString::Strcmp(Object, TEXT("DERIVED")) != 0
		|| FCString::Strcmp(Kind, TEXT("IMPLICIT_DEFAULT")) == 0;
}

static bool IndependentReference(const TCHAR* Object)
{
	return FCString::Strcmp(Object, TEXT("SCRIPT_REFERENCE")) == 0
		|| FCString::Strcmp(Object, TEXT("BASE")) == 0
		|| FCString::Strcmp(Object, TEXT("DERIVED")) == 0
		|| FCString::Strcmp(Object, TEXT("NATIVE_REFERENCE")) == 0;
}

static int32 IndependentExpected(const TCHAR* Call, const TCHAR* Kind, const TCHAR* Object)
{
	const int32 BaseValue =
		FCString::Strcmp(Kind, TEXT("IMPLICIT_DEFAULT")) == 0
			|| (FCString::Strcmp(Kind, TEXT("DECLARED_DEFAULT")) == 0
				&& FCString::Strcmp(Object, TEXT("NATIVE_VALUE")) == 0)
		? 0
		: 7;
	const bool bHasTransfer = FCString::Strcmp(Kind, TEXT("COPY")) == 0
		|| FCString::Strcmp(Call, TEXT("COPY_DECLARATION")) == 0
		|| FCString::Strcmp(Call, TEXT("ASSIGNMENT")) == 0;
	const bool bAliases = IndependentReference(Object) && FCString::Strcmp(Call, TEXT("BASE_CALL")) != 0;
	return bAliases && bHasTransfer ? 9 : BaseValue;
}

static FString IndependentNeedle(const TCHAR* Call, const TCHAR* Kind, const TCHAR* Object)
{
	if (FCString::Strcmp(Call, TEXT("BASE_CALL")) == 0)
	{
		return TEXT("super();");
	}
	if (FCString::Strcmp(Call, TEXT("COPY_DECLARATION")) == 0)
	{
		return TEXT("Copied = Selected;");
	}
	if (FCString::Strcmp(Call, TEXT("ASSIGNMENT")) == 0)
	{
		return TEXT("Assigned = Selected;");
	}
	if (FCString::Strcmp(Call, TEXT("TEMPORARY")) == 0 || FCString::Strcmp(Call, TEXT("RETURN")) == 0)
	{
		if (FCString::Strcmp(Object, TEXT("NATIVE_REFERENCE")) == 0)
		{
			return TEXT("MakeNativeReference");
		}
		if (FCString::Strcmp(Kind, TEXT("PARAMETERIZED")) == 0)
		{
			return TEXT("(7)");
		}
		if (FCString::Strcmp(Kind, TEXT("OVERLOADED")) == 0)
		{
			return TEXT("(3, 4)");
		}
		if (FCString::Strcmp(Kind, TEXT("CONVERSION")) == 0)
		{
			return TEXT("int64(int8(7))");
		}
		return TEXT("RecordConstructorCallRoute(");
	}
	if (FCString::Strcmp(Object, TEXT("NATIVE_VALUE")) == 0)
	{
		return TEXT("FNativeCaseValue");
	}
	if (FCString::Strcmp(Object, TEXT("NATIVE_REFERENCE")) == 0)
	{
		return TEXT("FNativeCaseReference");
	}
	return TEXT("FKindObject");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kCalls[] = {
		TEXT("LOCAL"), TEXT("TEMPORARY"), TEXT("FIELD"), TEXT("RETURN"),
		TEXT("ARGUMENT"), TEXT("BASE_CALL"), TEXT("COPY_DECLARATION"), TEXT("ASSIGNMENT")};
	static const TCHAR* const kKinds[] = {
		TEXT("IMPLICIT_DEFAULT"), TEXT("DECLARED_DEFAULT"), TEXT("PARAMETERIZED"),
		TEXT("OVERLOADED"), TEXT("COPY"), TEXT("CONVERSION")};
	static const TCHAR* const kObjects[] = {
		TEXT("SCRIPT_VALUE"), TEXT("SCRIPT_REFERENCE"), TEXT("BASE"),
		TEXT("DERIVED"), TEXT("NATIVE_VALUE"), TEXT("NATIVE_REFERENCE")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(288);
	for (int32 Index = 0; Index < 288; ++Index)
	{
		const TCHAR* const Call = kCalls[Index / 36];
		const TCHAR* const Kind = kKinds[(Index / 6) % 6];
		const TCHAR* const Object = kObjects[Index % 6];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CTOR-KIND-CALL-%s-%s-%s"), Call, Kind, Object);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Call, Kind, Object);
		Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Call, Kind, Object);
		Cell.Needle = IndependentNeedle(Call, Kind, Object);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.CtorKindCallGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][CtorKindCallGenerator]")
{
	using namespace CtorKindCallGeneratorTestHelpers;

	using AngelscriptTest::Generate::ECtorKindCallCall;
	using AngelscriptTest::Generate::ECtorKindCallKind;
	using AngelscriptTest::Generate::ECtorKindCallObject;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FCtorKindCallGenerator;
	using AngelscriptTest::Generate::FCtorKindCallParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FCtorKindCallGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CTOR-KIND-CALL")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangCtorKindCallLocalImplicitDefaultScriptValue")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("CtorKindCallGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("CtorKindCallGenerator dump path=%s cases=288 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 257);
	REQUIRE(Cases.Num() == 288);
	CHECK(RejectIds.Num() == 31);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(Aggregate.Contains(TEXT("int EntryLangCtorKindCallLocalImplicitDefaultScriptValue()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangCtorKindCallBaseCallImplicitDefaultScriptValue()")));
	CHECK(CountOccurrences(Aggregate, TEXT("void RecordConstructorKindSelected(int Marker)")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/CtorKindCallGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 ZeroCount = 0;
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
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Cases[Index].ExpectedException.IsEmpty());
			CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("constructor-selection")));
			CHECK_FALSE(Cases[Index].bLimitedObservation);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK((GeneratedBody.Contains(Expected.Needle) || Aggregate.Contains(Expected.Needle)));
			if (Expected.Expected == 0)
			{
				++ZeroCount;
			}
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 31);
	CHECK(ZeroCount > 0);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);

	FCtorKindCallParams DefaultParams;
	CHECK(Generator.BuildConstructorSelectionSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildConstructorSelectionSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildConstructorSelectionSource(DefaultParams).IsEmpty());
	DefaultParams.FunctionName.Reset();
	DefaultParams.Call = ECtorKindCallCall::BaseCall;
	CHECK(Generator.BuildConstructorSelectionSource(DefaultParams).IsEmpty());
	DefaultParams.Call = ECtorKindCallCall::Local;
	DefaultParams.Kind = static_cast<ECtorKindCallKind>(6);
	CHECK(Generator.BuildConstructorSelectionSource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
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
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CTOR-KIND-CALL-")) == 288);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 31);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/CtorKindCallGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("CtorKindCallGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

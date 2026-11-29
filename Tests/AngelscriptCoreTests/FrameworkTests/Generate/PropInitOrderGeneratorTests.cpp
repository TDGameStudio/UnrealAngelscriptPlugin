#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestPropInitOrderGenerator.h"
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
		FString StageNeedle;
		FString ReturnNeedle;
		FString TypeNeedle;
		int32 Expected = 0;
		bool bLimited = false;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-PROP-INIT-ORDER-BASE_ENTRY-BASE_FIRST-DEFAULT_VALUE-INT8");
	static constexpr const TCHAR* ZeroCaseId = ProbeCaseId;
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static int32 IndependentExpected(const TCHAR* Source)
	{
		return (FCString::Strcmp(Source, TEXT("DEFAULT_VALUE")) == 0
			|| FCString::Strcmp(Source, TEXT("DERIVED_REASSIGNMENT")) == 0)
			? 0
			: 1;
	}

	static int32 IndependentStage(const TCHAR* Observation)
	{
		if (FCString::Strcmp(Observation, TEXT("BASE_ENTRY")) == 0)
		{
			return 0;
		}
		if (FCString::Strcmp(Observation, TEXT("BASE_EXIT")) == 0)
		{
			return 1;
		}
		if (FCString::Strcmp(Observation, TEXT("DERIVED_ENTRY")) == 0)
		{
			return 2;
		}
		return 3;
	}

	static bool IndependentLimited(const TCHAR* Type)
	{
		return FCString::Strcmp(Type, TEXT("FLOAT32")) == 0
			|| FCString::Strcmp(Type, TEXT("FLOAT64")) == 0
			|| FCString::Strcmp(Type, TEXT("INT64")) == 0
			|| FCString::Strcmp(Type, TEXT("UINT64")) == 0
			|| FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0
			|| FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0;
	}

	static FString IndependentScriptType(const TCHAR* Type)
	{
		if (FCString::Strcmp(Type, TEXT("INT8")) == 0)
		{
			return TEXT("int8");
		}
		if (FCString::Strcmp(Type, TEXT("INT16")) == 0)
		{
			return TEXT("int16");
		}
		if (FCString::Strcmp(Type, TEXT("INT64")) == 0)
		{
			return TEXT("int64");
		}
		if (FCString::Strcmp(Type, TEXT("UINT8")) == 0)
		{
			return TEXT("uint8");
		}
		if (FCString::Strcmp(Type, TEXT("UINT16")) == 0)
		{
			return TEXT("uint16");
		}
		if (FCString::Strcmp(Type, TEXT("UINT")) == 0)
		{
			return TEXT("uint");
		}
		if (FCString::Strcmp(Type, TEXT("UINT64")) == 0)
		{
			return TEXT("uint64");
		}
		if (FCString::Strcmp(Type, TEXT("FLOAT32")) == 0)
		{
			return TEXT("float");
		}
		if (FCString::Strcmp(Type, TEXT("FLOAT64")) == 0)
		{
			return TEXT("double");
		}
		if (FCString::Strcmp(Type, TEXT("BOOL")) == 0)
		{
			return TEXT("bool");
		}
		if (FCString::Strcmp(Type, TEXT("ENUM")) == 0)
		{
			return TEXT("ENativeCaseEnum");
		}
		if (FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0)
		{
			return TEXT("NativeCaseAlias");
		}
		if (FCString::Strcmp(Type, TEXT("SCRIPT_VALUE")) == 0)
		{
			return TEXT("FScriptCaseValue");
		}
		if (FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0)
		{
			return TEXT("FNativeCaseValue");
		}
		return TEXT("int");
	}

	static FString IndependentTypeNeedle(const TCHAR* Type)
	{
		return FString::Printf(TEXT("\t%s Observed"), *IndependentScriptType(Type));
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kObservations[] = {
			TEXT("BASE_ENTRY"), TEXT("BASE_EXIT"), TEXT("DERIVED_ENTRY"), TEXT("DERIVED_EXIT")};
		static const TCHAR* const kPositions[] = {
			TEXT("BASE_FIRST"), TEXT("BASE_MIDDLE"), TEXT("BASE_LAST"), TEXT("DERIVED_FIRST"), TEXT("DERIVED_LAST")};
		static const TCHAR* const kSources[] = {
			TEXT("DEFAULT_VALUE"), TEXT("DECLARATION_INITIALIZER"), TEXT("OWNER_LITERAL_ASSIGNMENT"),
			TEXT("OWNER_SOURCE_ASSIGNMENT"), TEXT("DERIVED_REASSIGNMENT")};
		static const TCHAR* const kTypes[] = {
			TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"), TEXT("UINT8"), TEXT("UINT16"),
			TEXT("UINT"), TEXT("UINT64"), TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("BOOL"), TEXT("ENUM"),
			TEXT("TYPEDEF"), TEXT("SCRIPT_VALUE"), TEXT("NATIVE_VALUE")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(1500);
		for (int32 Index = 0; Index < 1500; ++Index)
		{
			const TCHAR* const Observation = kObservations[Index / 375];
			const TCHAR* const Position = kPositions[(Index / 75) % 5];
			const TCHAR* const Source = kSources[(Index / 15) % 5];
			const TCHAR* const Type = kTypes[Index % 15];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-PROP-INIT-ORDER-%s-%s-%s-%s"), Observation, Position, Source, Type);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Expected = IndependentExpected(Source);
			Cell.StageNeedle = FString::Printf(TEXT("const int ObservationStage = %d;"), IndependentStage(Observation));
			Cell.ReturnNeedle = FString::Printf(TEXT("return %d;"), Cell.Expected);
			Cell.TypeNeedle = IndependentTypeNeedle(Type);
			Cell.bLimited = IndependentLimited(Type);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.PropInitOrderGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][PropInitOrderGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EPropInitOrderObservation;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FPropInitOrderGenerator;
	using AngelscriptTest::Generate::FPropInitOrderParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FPropInitOrderGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-PROP-INIT-ORDER"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangPropInitOrderBaseEntryBaseFirstDefaultValueInt8"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("PropInitOrderGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("PropInitOrderGenerator dump path=%s cases=1500 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (1500));
	REQUIRE((Cases.Num()) == (1500));

	bool bFoundZero = false;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		CHECK((Cases[Index].bLimitedObservation) == (Expected.bLimited));
		if (Expected.CaseId == ZeroCaseId)
		{
			bFoundZero = true;
			CHECK((Expected.Expected) == (0));
		}
	}
	CHECK(bFoundZero);

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangPropInitOrderBaseEntryBaseFirstDefaultValueInt8()")));
	CHECK((CountOccurrences(Aggregate, TEXT("int RecordPropertyInitializationMarker(int Marker)"))) == (1));

	FPropInitOrderParams DefaultParams;
	CHECK(Generator.BuildPropertyInitializationSource(DefaultParams).Contains(TEXT("int Entry()")));
	FPropInitOrderParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildPropertyInitializationSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/PropInitOrderGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	using namespace AngelscriptTest::Generate::TestSupport;
	const TMap<FStringView, FStringView> AggregateIndex = IndexEntryFunctions(Aggregate);
	const TMap<FStringView, FStringView> RepresentativeIndex = IndexEntryFunctions(Representative);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FStringView* GeneratedBody = AggregateIndex.Find(FStringView(Expected.EntryName));
		REQUIRE(GeneratedBody != nullptr);
		CHECK(ViewContains(*GeneratedBody, Expected.StageNeedle));
		CHECK(ViewContains(*GeneratedBody, Expected.ReturnNeedle));
		const FString DerivedDecl = FString::Printf(
			TEXT("class FPropertyInitializationDerived_%s :"),
			*Expected.EntryName);
		const FString DerivedCtor = FString::Printf(
			TEXT("FPropertyInitializationDerived_%s();"),
			*Expected.EntryName);
		CHECK(ViewContains(*GeneratedBody, DerivedCtor));
		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
		CHECK(CaseSource.Contains(DerivedDecl));
		CHECK(CaseSource.Contains(Expected.TypeNeedle));
		if (const FStringView* GoldBody = RepresentativeIndex.Find(FStringView(Expected.EntryName)))
		{
			CHECK((*GeneratedBody) == (*GoldBody));
		}
	}

	FPropInitOrderParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildPropertyInitializationSource(InvalidName).IsEmpty());
	FPropInitOrderParams InvalidEnum = DefaultParams;
	InvalidEnum.Observation = static_cast<EPropInitOrderObservation>(4);
	CHECK(Generator.BuildPropertyInitializationSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK((Generator.GetExpected(ZeroCaseId)) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (0));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-PROP-INIT-ORDER-"))) == (1500));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (0));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/PropInitOrderGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("PropInitOrderGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestInhCastGenerator.h"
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
		FString Needle;
		int32 Expected = 0;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-INH-CAST-MUTABLE-EXACT-ASSIGN");
	static constexpr const TCHAR* ZeroCaseId = TEXT("LANG-INH-CAST-MUTABLE-SIBLING-IDENTITY_COMPARE");

	static bool IndependentSuccess(const TCHAR* Relation)
	{
		return FCString::Strcmp(Relation, TEXT("EXACT")) == 0
			|| FCString::Strcmp(Relation, TEXT("UPCAST")) == 0
			|| FCString::Strcmp(Relation, TEXT("DOWNCAST_SUCCESS")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Relation, const TCHAR* Use)
	{
		if (FCString::Strcmp(Use, TEXT("IDENTITY_COMPARE")) == 0)
		{
			return (IndependentSuccess(Relation) || FCString::Strcmp(Relation, TEXT("NULL")) == 0) ? 1 : 0;
		}
		return IndependentSuccess(Relation) ? 2 : -1;
	}

	static FString IndependentNeedle(const TCHAR* Relation)
	{
		return FCString::Strcmp(Relation, TEXT("UPCAST")) == 0
			? FString(TEXT("cast<FCastRoot>"))
			: FString(TEXT("cast<FCastDerived>"));
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kConstness[] = {TEXT("MUTABLE"), TEXT("CONST")};
		static const TCHAR* const kRelations[] = {
			TEXT("EXACT"), TEXT("UPCAST"), TEXT("DOWNCAST_SUCCESS"), TEXT("DOWNCAST_FAILURE"),
			TEXT("SIBLING"), TEXT("NULL")};
		static const TCHAR* const kUses[] = {
			TEXT("ASSIGN"), TEXT("ARGUMENT"), TEXT("RETURN"), TEXT("IDENTITY_COMPARE"), TEXT("MEMBER_CALL")};
		TArray<FExpectedCell> Cells;
		Cells.SetNum(60);
		for (int32 Index = 0; Index < 60; ++Index)
		{
			const TCHAR* const Constness = kConstness[Index / 30];
			const TCHAR* const Relation = kRelations[(Index / 5) % 6];
			const TCHAR* const Use = kUses[Index % 5];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-INH-CAST-%s-%s-%s"), Constness, Relation, Use);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Expected = IndependentExpected(Relation, Use);
			Cell.Needle = IndependentNeedle(Relation);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.InhCastGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][InhCastGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EInhCastConstness;
	using AngelscriptTest::Generate::EInhCastRelation;
	using AngelscriptTest::Generate::EInhCastUse;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FInhCastGenerator;
	using AngelscriptTest::Generate::FInhCastParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FInhCastGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-INH-CAST"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangInhCastMutableExactAssign"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("InhCastGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("InhCastGenerator dump path=%s cases=60 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (60));
	REQUIRE((Cases.Num()) == (60));

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
	}
	CHECK((RejectCount) == (0));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangInhCastMutableExactAssign()")));
	CHECK((CountOccurrences(Aggregate, TEXT("class FCastRoot"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("int ObserveCast"))) == (60));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FInhCastParams DefaultParams;
	CHECK(Generator.BuildInheritanceCastSource(DefaultParams).Contains(TEXT("int Entry()")));
	FInhCastParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildInheritanceCastSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildInheritanceCastSource(ProbeParams).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/InhCastGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
		{
			INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("%s missing %s sourceLen=%d"), *Expected.CaseId, *Expected.Needle, CaseSource.Len())));
			CHECK(CaseSource.Contains(Expected.Needle));
		}
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FInhCastParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildInheritanceCastSource(InvalidName).IsEmpty());
	FInhCastParams InvalidEnum = DefaultParams;
	InvalidEnum.Relation = static_cast<EInhCastRelation>(6);
	CHECK(Generator.BuildInheritanceCastSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-INH-ACCESS-DEFAULT-FIELD-OWNER")).IsEmpty());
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
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (2));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-INH-CAST-"))) == (60));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (0));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/InhCastGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("InhCastGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

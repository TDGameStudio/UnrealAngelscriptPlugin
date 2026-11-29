#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestRefForkDerivedInrefGenerator.h"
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
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-REF-FORK-DERIVED-TO-BASE-INREF");

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		TArray<FExpectedCell> Cells;
		Cells.SetNum(1);
		Cells[0].CaseId = ProbeCaseId;
		Cells[0].EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(ProbeCaseId);
		Cells[0].Needle = TEXT("RequireRootInput(Source, Source)");
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.RefForkDerivedInrefGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][RefForkDerivedInrefGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::ERefForkDerivedInrefSource;
	using AngelscriptTest::Generate::ERefForkDerivedInrefTarget;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FRefForkDerivedInrefGenerator;
	using AngelscriptTest::Generate::FRefForkDerivedInrefParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FRefForkDerivedInrefGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-REF-FORK-DERIVED-INREF"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangRefForkDerivedToBaseInref"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("RefForkDerivedInrefGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("RefForkDerivedInrefGenerator dump path=%s cases=1 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (0));
	CHECK((Aggregate) == (FString()));
	CHECK((RepeatAggregate) == (Aggregate));
	REQUIRE((Cases.Num()) == (1));
	REQUIRE((RejectIds.Num()) == (1));
	REQUIRE((ExpectedCells.Num()) == (1));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/RefForkDerivedInrefGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString()));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
		CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
		CHECK(RejectIds.Contains(Expected.CaseId));
		const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
		CHECK(RejectSource.Contains(Expected.Needle));
		CHECK(RejectSource.Contains(TEXT("FRefDerived Source")));
		CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
		FString GeneratedBody;
		CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	const FString OwnedReject = Generator.BuildRejectSource(ProbeCaseId);
	CHECK((Generator.BuildRejectSource(ProbeCaseId)) == (OwnedReject));

	FRefForkDerivedInrefParams DefaultParams;
	CHECK(Generator.BuildRefForkDerivedInrefSource(DefaultParams).IsEmpty());
	FRefForkDerivedInrefParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildRefForkDerivedInrefSource(ProbeParams).IsEmpty());
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildRefForkDerivedInrefSource(ProbeParams).IsEmpty());
	DefaultParams.Source = static_cast<ERefForkDerivedInrefSource>(1);
	CHECK(Generator.BuildRefForkDerivedInrefSource(DefaultParams).IsEmpty());
	DefaultParams.Source = ERefForkDerivedInrefSource::Derived;
	DefaultParams.Target = static_cast<ERefForkDerivedInrefTarget>(1);
	CHECK(Generator.BuildRefForkDerivedInrefSource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/RefForkDerivedInrefGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\RefForkDerivedInrefGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-REF-FORK-DERIVED-TO-BASE-INREF"))) == (1));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (1));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/RefForkDerivedInrefGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("RefForkDerivedInrefGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

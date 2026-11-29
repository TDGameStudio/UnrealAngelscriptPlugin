#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestRefResolutionGenerator.h"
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
		bool bReject = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-REF-RESOLUTION-MUTABLE_EXACT-DIRECT-MUTABLE_LVALUE");

	static bool IndependentReject(const TCHAR* Candidate, const TCHAR* Site, const TCHAR* Source)
	{
		if (FCString::Strcmp(Candidate, TEXT("MISSING_CANDIDATE")) == 0
			|| FCString::Strcmp(Candidate, TEXT("INCOMPATIBLE_CANDIDATE")) == 0)
		{
			return true;
		}
		if (FCString::Strcmp(Candidate, TEXT("MUTABLE_EXACT")) == 0 && FCString::Strcmp(Source, TEXT("CONST_LVALUE")) == 0)
		{
			return true;
		}
		if (FCString::Strcmp(Candidate, TEXT("CONST_PAIR")) == 0 && FCString::Strcmp(Source, TEXT("CONST_LVALUE")) != 0)
		{
			return true;
		}
		return FCString::Strcmp(Candidate, TEXT("NULL_PAIR")) == 0
			&& FCString::Strcmp(Source, TEXT("NULL")) == 0
			&& FCString::Strcmp(Site, TEXT("DIRECT")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Candidate, const TCHAR* Source)
	{
		if (FCString::Strcmp(Candidate, TEXT("RETURN_COVARIANCE")) == 0)
		{
			return 1;
		}
		if (FCString::Strcmp(Candidate, TEXT("MUTABLE_EXACT")) == 0)
		{
			return 101;
		}
		if (FCString::Strcmp(Candidate, TEXT("CONST_PAIR")) == 0)
		{
			return FCString::Strcmp(Source, TEXT("CONST_LVALUE")) == 0 ? 202 : 201;
		}
		if (FCString::Strcmp(Candidate, TEXT("VALUE_VS_IN")) == 0)
		{
			return FCString::Strcmp(Source, TEXT("CONST_LVALUE")) == 0 ? 302 : 301;
		}
		if (FCString::Strcmp(Candidate, TEXT("BASE_VS_DERIVED")) == 0)
		{
			return FCString::Strcmp(Source, TEXT("DERIVED_VIEW")) == 0 ? 402 : 401;
		}
		if (FCString::Strcmp(Candidate, TEXT("NULL_PAIR")) == 0)
		{
			return 601;
		}
		if (FCString::Strcmp(Candidate, TEXT("NUMERIC_CONVERSION")) == 0)
		{
			return 701;
		}
		if (FCString::Strcmp(Candidate, TEXT("COMPETING_CONVERSIONS")) == 0)
		{
			return 802;
		}
		return 0;
	}

	static FString IndependentNeedle(const TCHAR* Candidate, const TCHAR* Site, const TCHAR* Source)
	{
		if (FCString::Strcmp(Site, TEXT("HELPER")) == 0)
		{
			return TEXT("InvokeThroughHelper");
		}
		if (FCString::Strcmp(Candidate, TEXT("NUMERIC_CONVERSION")) == 0
			|| FCString::Strcmp(Candidate, TEXT("COMPETING_CONVERSIONS")) == 0)
		{
			return FCString::Strcmp(Source, TEXT("NULL")) == 0 ? TEXT("SelectReference(0)") : TEXT(".GetValue())");
		}
		if (FCString::Strcmp(Source, TEXT("MUTABLE_LVALUE")) == 0)
		{
			return TEXT("MakeRefRoot(31)");
		}
		if (FCString::Strcmp(Source, TEXT("CONST_LVALUE")) == 0)
		{
			return TEXT("const FRefRoot Source = MakeRefRoot(32);");
		}
		if (FCString::Strcmp(Source, TEXT("TEMPORARY")) == 0)
		{
			return TEXT("MakeRefRoot(33)");
		}
		if (FCString::Strcmp(Source, TEXT("FIELD")) == 0)
		{
			return TEXT("Owner.Field");
		}
		if (FCString::Strcmp(Source, TEXT("PARAMETER")) == 0)
		{
			return TEXT("MakeRefRoot(35)");
		}
		if (FCString::Strcmp(Source, TEXT("BASE_VIEW")) == 0)
		{
			return TEXT("MakeRefDerivedAsRoot(36)");
		}
		if (FCString::Strcmp(Source, TEXT("DERIVED_VIEW")) == 0)
		{
			return TEXT("MakeRefDerived(37)");
		}
		return TEXT("FRefRoot Source = nullptr;");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kCandidates[] = {
			TEXT("MUTABLE_EXACT"), TEXT("CONST_PAIR"), TEXT("VALUE_VS_IN"), TEXT("BASE_VS_DERIVED"),
			TEXT("RETURN_COVARIANCE"), TEXT("NULL_PAIR"), TEXT("NUMERIC_CONVERSION"), TEXT("COMPETING_CONVERSIONS"),
			TEXT("MISSING_CANDIDATE"), TEXT("INCOMPATIBLE_CANDIDATE")};
		static const TCHAR* const kSites[] = {TEXT("DIRECT"), TEXT("HELPER")};
		static const TCHAR* const kSources[] = {
			TEXT("MUTABLE_LVALUE"), TEXT("CONST_LVALUE"), TEXT("TEMPORARY"), TEXT("FIELD"),
			TEXT("PARAMETER"), TEXT("BASE_VIEW"), TEXT("DERIVED_VIEW"), TEXT("NULL")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(160);
		for (int32 Index = 0; Index < 160; ++Index)
		{
			const TCHAR* const Candidate = kCandidates[Index / 16];
			const TCHAR* const Site = kSites[(Index / 8) % 2];
			const TCHAR* const Source = kSources[Index % 8];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-REF-RESOLUTION-%s-%s-%s"), Candidate, Site, Source);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Candidate, Site, Source);
			Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Candidate, Source);
			Cell.Needle = IndependentNeedle(Candidate, Site, Source);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.RefResolutionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][RefResolutionGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::ERefResolutionCandidate;
	using AngelscriptTest::Generate::ERefResolutionSite;
	using AngelscriptTest::Generate::ERefResolutionSource;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FRefResolutionGenerator;
	using AngelscriptTest::Generate::FRefResolutionParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FRefResolutionGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-REF-RESOLUTION"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangRefResolutionMutableExactDirectMutableLvalue"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("RefResolutionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("RefResolutionGenerator dump path=%s cases=160 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (111));
	REQUIRE((Cases.Num()) == (160));
	REQUIRE((RejectIds.Num()) == (49));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK((CountOccurrences(Aggregate, TEXT("struct FResolutionOwner"))) == (1));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/RefResolutionGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
		CHECK(CaseSource.Contains(Expected.Needle));
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString()));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(RejectIds.Contains(Expected.CaseId));
			CHECK((Generator.BuildRejectSource(Expected.CaseId)) == (CaseSource));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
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
	CHECK((RejectCount) == (49));

	FRefResolutionParams DefaultParams;
	CHECK(Generator.BuildReferenceResolutionSource(DefaultParams).Contains(TEXT("int Entry()")));
	FRefResolutionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildReferenceResolutionSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildReferenceResolutionSource(ProbeParams).IsEmpty());
	FRefResolutionParams RejectParams;
	RejectParams.Candidate = ERefResolutionCandidate::MissingCandidate;
	CHECK(Generator.BuildReferenceResolutionSource(RejectParams).IsEmpty());
	DefaultParams.Candidate = static_cast<ERefResolutionCandidate>(10);
	CHECK(Generator.BuildReferenceResolutionSource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-REF-RESOLUTION-"))) == (160));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (49));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/RefResolutionGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("RefResolutionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

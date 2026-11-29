#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestRefLifetimeGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-REF-LIFETIME-IDENTITY-OWNER_LIVE-NONE");
	static constexpr const TCHAR* ZeroCaseId = TEXT("LANG-REF-LIFETIME-IDENTITY-OWNER_LIVE-NONE");

	static bool IndependentReject(const TCHAR* Owner)
	{
		return FCString::Strcmp(Owner, TEXT("MODULE_RETAINED")) == 0
			|| FCString::Strcmp(Owner, TEXT("MODULE_DISCARDED")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Owner, const TCHAR* Reference)
	{
		if (IndependentReject(Owner))
		{
			return 0;
		}
		if (FCString::Strcmp(Owner, TEXT("GC_CYCLE")) == 0)
		{
			return 1;
		}
		return FCString::Strcmp(Reference, TEXT("NONE")) == 0 ? 0 : 1;
	}

	static FString IndependentNeedle(const TCHAR* Owner, const TCHAR* Reference)
	{
		if (IndependentReject(Owner))
		{
			return TEXT("FRefRoot GReferenceOwner;");
		}
		if (FCString::Strcmp(Owner, TEXT("GC_CYCLE")) == 0)
		{
			return TEXT("return 1;");
		}
		if (FCString::Strcmp(Owner, TEXT("RETURNED_ALIAS")) == 0)
		{
			return TEXT("FRefRoot Returned = Primary;");
		}
		if (FCString::Strcmp(Reference, TEXT("NONE")) == 0)
		{
			return TEXT("FRefRoot Primary = nullptr;");
		}
		if (FCString::Strcmp(Reference, TEXT("MULTIPLE_ALIASES")) == 0)
		{
			return TEXT("FRefRoot AliasA = Primary;");
		}
		if (FCString::Strcmp(Reference, TEXT("CYCLE")) == 0)
		{
			return TEXT("Primary.Link(Primary);");
		}
		return TEXT("FRefRoot Primary = MakeRefRoot(41);");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kObservations[] = {
			TEXT("IDENTITY"), TEXT("REFCOUNT"), TEXT("WEAK_FLAG"), TEXT("DESTRUCTION"), TEXT("GC_STATS")};
		static const TCHAR* const kOwners[] = {
			TEXT("OWNER_LIVE"), TEXT("SCOPE_EXIT"), TEXT("RETURNED_ALIAS"), TEXT("MODULE_RETAINED"),
			TEXT("MODULE_DISCARDED"), TEXT("CONTEXT_RETAINED"), TEXT("CONTEXT_RELEASED"), TEXT("GC_CYCLE")};
		static const TCHAR* const kReferences[] = {
			TEXT("NONE"), TEXT("ONE_ALIAS"), TEXT("MULTIPLE_ALIASES"), TEXT("CYCLE"), TEXT("WEAK_FLAG")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(200);
		for (int32 Index = 0; Index < 200; ++Index)
		{
			const TCHAR* const Observation = kObservations[Index / 40];
			const TCHAR* const Owner = kOwners[(Index / 5) % 8];
			const TCHAR* const Reference = kReferences[Index % 5];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-REF-LIFETIME-%s-%s-%s"), Observation, Owner, Reference);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Owner);
			Cell.Expected = IndependentExpected(Owner, Reference);
			Cell.Needle = IndependentNeedle(Owner, Reference);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.RefLifetimeGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][RefLifetimeGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::ERefLifetimeObservation;
	using AngelscriptTest::Generate::ERefLifetimeOwner;
	using AngelscriptTest::Generate::ERefLifetimeReference;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FRefLifetimeGenerator;
	using AngelscriptTest::Generate::FRefLifetimeParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FRefLifetimeGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-REF-LIFETIME"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangRefLifetimeIdentityOwnerLiveNone"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("RefLifetimeGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("RefLifetimeGenerator dump path=%s cases=200 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (150));
	REQUIRE((Cases.Num()) == (200));
	REQUIRE((RejectIds.Num()) == (50));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/RefLifetimeGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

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
			CHECK(RejectSource.Contains(Expected.Needle));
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
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Cases[Index].bLimitedObservation);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			if (Representative.Contains(Expected.EntryName))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK((GeneratedBody) == (GoldBody));
			}
			if (Expected.Expected == 0)
			{
				++ZeroCount;
			}
		}
	}
	CHECK((RejectCount) == (50));
	CHECK(ZeroCount > 0);

	FRefLifetimeParams DefaultParams;
	CHECK(Generator.BuildReferenceLifetimeSource(DefaultParams).Contains(TEXT("int Entry()")));
	FRefLifetimeParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildReferenceLifetimeSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildReferenceLifetimeSource(ProbeParams).IsEmpty());
	FRefLifetimeParams RejectParams;
	RejectParams.Owner = ERefLifetimeOwner::ModuleRetained;
	CHECK(Generator.BuildReferenceLifetimeSource(RejectParams).IsEmpty());
	DefaultParams.Owner = static_cast<ERefLifetimeOwner>(8);
	CHECK(Generator.BuildReferenceLifetimeSource(DefaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK((Generator.GetExpected(ZeroCaseId)) == (0));
	bool bFoundZeroCase = false;
	for (const FGeneratedCaseInfo& Info : Cases)
	{
		if (Info.CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Info.ExpectedReturn.IsSet());
			CHECK((Info.ExpectedReturn.Get(MIN_int32)) == (0));
		}
	}
	CHECK(bFoundZeroCase);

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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-REF-LIFETIME-"))) == (200));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (50));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/RefLifetimeGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("RefLifetimeGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

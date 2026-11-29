#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestRefFailureGenerator.h"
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
		bool bReject = false;
		bool bFault = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-REF-FAILURE-NULL_MEMBER_ACCESS-FRESH_MODULE");

	static FString IndependentNeedle(const TCHAR* Failure)
	{
		if (FCString::Strcmp(Failure, TEXT("EXPLICIT_HANDLE")) == 0)
		{
			return TEXT("FRefRoot@ Explicit");
		}
		if (FCString::Strcmp(Failure, TEXT("CONST_REMOVAL")) == 0)
		{
			return TEXT("const FRefRoot ReadOnly");
		}
		if (FCString::Strcmp(Failure, TEXT("TEMPORARY_OUT")) == 0)
		{
			return TEXT("WriteTemporaryOut(MakeRefRoot(4))");
		}
		if (FCString::Strcmp(Failure, TEXT("EXPIRED_LOCAL_RETURN")) == 0)
		{
			return TEXT("ReturnExpiredLocal()");
		}
		if (FCString::Strcmp(Failure, TEXT("UNRELATED_ASSIGNMENT")) == 0)
		{
			return TEXT("FRefUnrelated Other");
		}
		if (FCString::Strcmp(Failure, TEXT("UNRELATED_CAST")) == 0)
		{
			return TEXT("cast<FRefDerived>(Other)");
		}
		if (FCString::Strcmp(Failure, TEXT("NULL_MEMBER_ACCESS")) == 0)
		{
			return TEXT("Missing.GetValue()");
		}
		if (FCString::Strcmp(Failure, TEXT("STALE_MODULE_OBJECT")) == 0)
		{
			return TEXT("FModuleOwnedReference Value");
		}
		if (FCString::Strcmp(Failure, TEXT("AMBIGUOUS_OVERLOAD")) == 0)
		{
			return TEXT("SelectAmbiguous(nullptr)");
		}
		return TEXT("MutateDerived(Root)");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kFailures[] = {
			TEXT("EXPLICIT_HANDLE"), TEXT("CONST_REMOVAL"), TEXT("TEMPORARY_OUT"), TEXT("EXPIRED_LOCAL_RETURN"),
			TEXT("UNRELATED_ASSIGNMENT"), TEXT("UNRELATED_CAST"), TEXT("NULL_MEMBER_ACCESS"),
			TEXT("STALE_MODULE_OBJECT"), TEXT("AMBIGUOUS_OVERLOAD"), TEXT("INCOMPATIBLE_INOUT")};
		static const TCHAR* const kRecoveries[] = {TEXT("FRESH_MODULE"), TEXT("SAME_MODULE_OR_CONTEXT")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(20);
		for (int32 Index = 0; Index < 20; ++Index)
		{
			const TCHAR* const Failure = kFailures[Index / 2];
			const TCHAR* const Recovery = kRecoveries[Index % 2];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-REF-FAILURE-%s-%s"), Failure, Recovery);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Needle = IndependentNeedle(Failure);
			Cell.bFault = FCString::Strcmp(Failure, TEXT("NULL_MEMBER_ACCESS")) == 0;
			Cell.bReject = !Cell.bFault;
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.RefFailureGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][RefFailureGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::ERefFailureKind;
	using AngelscriptTest::Generate::ERefFailureRecovery;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FRefFailureGenerator;
	using AngelscriptTest::Generate::FRefFailureParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FRefFailureGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-REF-FAILURE"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangRefFailureNullMemberAccessFreshModule"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("RefFailureGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("RefFailureGenerator dump path=%s cases=20 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (2));
	REQUIRE((Cases.Num()) == (20));
	REQUIRE((RejectIds.Num()) == (18));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK((CountOccurrences(Aggregate, TEXT("int RecoverReferenceFailure"))) == (1));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/RefFailureGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 FaultCount = 0;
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
			++FaultCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK((Cases[Index].ExpectedException) == (FString(TEXT("Null pointer access"))));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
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
		}
	}
	CHECK((RejectCount) == (18));
	CHECK((FaultCount) == (2));

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (OwnedCase));
	CHECK(OwnedCase.Contains(TEXT("int RecoverReferenceFailure()")));

	FRefFailureParams DefaultParams;
	CHECK(Generator.BuildReferenceFailureSource(DefaultParams).IsEmpty());
	FRefFailureParams FaultParams;
	FaultParams.Failure = ERefFailureKind::NullMemberAccess;
	CHECK(Generator.BuildReferenceFailureSource(FaultParams).Contains(TEXT("int Entry()")));
	FaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildReferenceFailureSource(FaultParams).Contains(TEXT("int ProbeEntry()")));
	FaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildReferenceFailureSource(FaultParams).IsEmpty());
	FaultParams.FunctionName.Reset();
	FaultParams.Failure = static_cast<ERefFailureKind>(10);
	CHECK(Generator.BuildReferenceFailureSource(FaultParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-REF-FAILURE-"))) == (20));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (18));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/RefFailureGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("RefFailureGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

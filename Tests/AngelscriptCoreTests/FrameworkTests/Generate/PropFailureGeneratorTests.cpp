#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestPropFailureGenerator.h"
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
		FString Exception;
		bool bReject = false;
		bool bNull = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-PROP-FAILURE-NULL_RECEIVER-DIRECT-FRESH_MODULE");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentReject(const TCHAR* Failure)
	{
		return FCString::Strcmp(Failure, TEXT("REMOVED_PROPERTY_DECORATOR")) == 0
			|| FCString::Strcmp(Failure, TEXT("REMOVED_VIRTUAL_PROPERTY")) == 0
			|| FCString::Strcmp(Failure, TEXT("MISSING_GETTER")) == 0
			|| FCString::Strcmp(Failure, TEXT("MISSING_SETTER")) == 0
			|| FCString::Strcmp(Failure, TEXT("REGISTERED_MISMATCHED_TYPES")) == 0
			|| FCString::Strcmp(Failure, TEXT("REGISTERED_DUPLICATE_GETTER")) == 0
			|| FCString::Strcmp(Failure, TEXT("REGISTERED_DUPLICATE_SETTER")) == 0
			|| FCString::Strcmp(Failure, TEXT("INACCESSIBLE_FIELD")) == 0
			|| FCString::Strcmp(Failure, TEXT("COMPOUND_VALUE_RECEIVER")) == 0;
	}

	static bool IndependentDivide(const TCHAR* Failure)
	{
		return FCString::Strcmp(Failure, TEXT("RECURSIVE_GETTER")) == 0
			|| FCString::Strcmp(Failure, TEXT("RECURSIVE_SETTER")) == 0
			|| FCString::Strcmp(Failure, TEXT("THROWING_GETTER")) == 0
			|| FCString::Strcmp(Failure, TEXT("THROWING_SETTER")) == 0;
	}

	static FString IndependentNeedle(const TCHAR* Failure, const TCHAR* Probe)
	{
		if (FCString::Strcmp(Failure, TEXT("REMOVED_PROPERTY_DECORATOR")) == 0)
		{
			return TEXT("int GetValue() property");
		}
		if (FCString::Strcmp(Failure, TEXT("REMOVED_VIRTUAL_PROPERTY")) == 0)
		{
			return TEXT("\t\tget");
		}
		if (FCString::Strcmp(Failure, TEXT("INACCESSIBLE_FIELD")) == 0)
		{
			return TEXT("private int Hidden = 7;");
		}
		if (FCString::Strcmp(Failure, TEXT("COMPOUND_VALUE_RECEIVER")) == 0)
		{
			return TEXT("Receiver.Access += 5;");
		}
		if (FCString::Strcmp(Failure, TEXT("NULL_RECEIVER")) == 0)
		{
			return TEXT("FPropertyFailure Receiver = nullptr;");
		}
		if (IndependentDivide(Failure))
		{
			return FCString::Strcmp(Probe, TEXT("ALTERNATE_PATH")) == 0
				? TEXT("return InvokePropertyFailure(Receiver);")
				: TEXT("return 1 / Zero;");
		}
		return TEXT("Receiver.Value");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kFailures[] = {
			TEXT("REMOVED_PROPERTY_DECORATOR"), TEXT("REMOVED_VIRTUAL_PROPERTY"), TEXT("MISSING_GETTER"),
			TEXT("MISSING_SETTER"), TEXT("REGISTERED_MISMATCHED_TYPES"), TEXT("REGISTERED_DUPLICATE_GETTER"),
			TEXT("REGISTERED_DUPLICATE_SETTER"), TEXT("RECURSIVE_GETTER"), TEXT("RECURSIVE_SETTER"),
			TEXT("THROWING_GETTER"), TEXT("THROWING_SETTER"), TEXT("NULL_RECEIVER"),
			TEXT("INACCESSIBLE_FIELD"), TEXT("COMPOUND_VALUE_RECEIVER")};
		static const TCHAR* const kProbes[] = {TEXT("DIRECT"), TEXT("ALTERNATE_PATH")};
		static const TCHAR* const kRecoveries[] = {TEXT("FRESH_MODULE"), TEXT("SAME_MODULE_OR_CONTEXT")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(56);
		for (int32 Index = 0; Index < 56; ++Index)
		{
			const TCHAR* const Failure = kFailures[Index / 4];
			const TCHAR* const Probe = kProbes[(Index / 2) % 2];
			const TCHAR* const Recovery = kRecoveries[Index % 2];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-PROP-FAILURE-%s-%s-%s"), Failure, Probe, Recovery);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Failure);
			Cell.bNull = FCString::Strcmp(Failure, TEXT("NULL_RECEIVER")) == 0;
			Cell.Needle = IndependentNeedle(Failure, Probe);
			Cell.Exception = Cell.bNull ? TEXT("Null pointer access") : TEXT("Divide by zero");
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.PropFailureGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][PropFailureGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EPropFailureKind;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FPropFailureGenerator;
	using AngelscriptTest::Generate::FPropFailureParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FPropFailureGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-PROP-FAILURE"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangPropFailureNullReceiverDirectFreshModule"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("PropFailureGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("PropFailureGenerator dump path=%s cases=56 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (20));
	REQUIRE((Cases.Num()) == (56));
	REQUIRE((RejectIds.Num()) == (36));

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
			CHECK(RejectSource.Contains(TEXT("// Recovery:")));
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
		}
		else
		{
			++FaultCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK((Cases[Index].ExpectedException) == (Expected.Exception));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
		}
	}
	CHECK((RejectCount) == (36));
	CHECK((FaultCount) == (20));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangPropFailureNullReceiverDirectFreshModule()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangPropFailureRemovedPropertyDecorator")));

	FPropFailureParams DefaultParams;
	CHECK(Generator.BuildPropertyFailureSource(DefaultParams).IsEmpty());
	FPropFailureParams ProbeParams;
	ProbeParams.Failure = EPropFailureKind::NullReceiver;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildPropertyFailureSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	FPropFailureParams EmptyName = ProbeParams;
	EmptyName.FunctionName.Reset();
	CHECK(Generator.BuildPropertyFailureSource(EmptyName).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/PropFailureGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		if (Expected.bReject)
		{
			continue;
		}
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.Needle));
		if (!Expected.bNull)
		{
			CHECK(Generator.BuildCaseSource(Expected.CaseId).Contains(TEXT("1 / Zero")));
		}
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FPropFailureParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildPropertyFailureSource(InvalidName).IsEmpty());
	FPropFailureParams InvalidEnum = ProbeParams;
	InvalidEnum.Failure = static_cast<EPropFailureKind>(14);
	CHECK(Generator.BuildPropertyFailureSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-PROP-FAILURE-"))) == (56));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (36));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/PropFailureGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("PropFailureGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

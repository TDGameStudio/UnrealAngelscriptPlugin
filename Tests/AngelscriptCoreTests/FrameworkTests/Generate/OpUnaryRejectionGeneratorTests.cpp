#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpUnaryRejectionGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-OP-UNARY-REJECTION-MUTABLE_LVALUE-POSITIVE_BOOL");

	static const TCHAR* FailureNeedle(const int32 Failure)
	{
		switch (Failure)
		{
		case 0:
			return TEXT("+Value");
		case 1:
			return TEXT("-Value");
		case 2:
			return TEXT("~Value");
		case 3:
			return TEXT("!Value");
		case 4:
			return TEXT("!Value");
		case 5:
			return TEXT("!Value");
		case 6:
			return TEXT("~Value");
		default:
			return TEXT("~Value");
		}
	}

	static FString IndependentNeedle(const int32 Category, const int32 Failure)
	{
		if (Category == 2)
		{
			return FString::Printf(TEXT("%sMakeInvalidUnaryTemporary"), Failure < 3 && Failure != 2 && Failure != 0 && Failure != 1
				? TEXT("!")
				: (Failure == 0 ? TEXT("+") : (Failure == 1 ? TEXT("-") : (Failure == 2 || Failure >= 6 ? TEXT("~") : TEXT("!")))));
		}
		if (Category == 3)
		{
			return TEXT("Owner.Value");
		}
		if (Category == 4)
		{
			return Failure == 0 ? TEXT("+Input") : (Failure == 1 ? TEXT("-Input") : (Failure == 2 || Failure >= 6 ? TEXT("~Input") : TEXT("!Input")));
		}
		return FailureNeedle(Failure);
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kCategories[] = {
			TEXT("MUTABLE_LVALUE"), TEXT("CONST_LVALUE"), TEXT("TEMPORARY"), TEXT("FIELD"), TEXT("ALIAS")};
		static const TCHAR* const kFailures[] = {
			TEXT("POSITIVE_BOOL"), TEXT("NEGATIVE_BOOL"), TEXT("BIT_NOT_BOOL"), TEXT("LOGICAL_NOT_SIGNED"),
			TEXT("LOGICAL_NOT_UNSIGNED"), TEXT("LOGICAL_NOT_FLOAT"), TEXT("BIT_NOT_FLOAT32"), TEXT("BIT_NOT_FLOAT64")};
		TArray<FExpectedCell> Cells;
		Cells.SetNum(40);
		for (int32 Index = 0; Index < 40; ++Index)
		{
			const int32 Category = Index / 8;
			const int32 Failure = Index % 8;
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-UNARY-REJECTION-%s-%s"),
				kCategories[Category],
				kFailures[Failure]);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Needle = IndependentNeedle(Category, Failure);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpUnaryRejectionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpUnaryRejectionGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpUnaryRejectionCategory;
	using AngelscriptTest::Generate::EOpUnaryRejectionFailure;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpUnaryRejectionGenerator;
	using AngelscriptTest::Generate::FOpUnaryRejectionParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpUnaryRejectionGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-UNARY-REJECTION"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpUnaryRejectionMutableLvaluePositiveBool"))));

	int32 CaseCount = 1;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpUnaryRejectionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpUnaryRejectionGenerator dump path=%s cases=40 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (0));
	REQUIRE((Cases.Num()) == (40));
	REQUIRE((RejectIds.Num()) == (40));
	CHECK(Aggregate.IsEmpty());
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpUnaryRejectionGenerator/RepresentativeSources.as"));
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
		CHECK(RejectSource.Contains(TEXT("UNARY_CAUSE")));
		CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	const FString OwnedReject = Generator.BuildRejectSource(ProbeCaseId);
	CHECK((Generator.BuildRejectSource(ProbeCaseId)) == (OwnedReject));

	FOpUnaryRejectionParams DefaultParams;
	CHECK(Generator.BuildUnaryFailureSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildUnaryFailureSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildUnaryFailureSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildUnaryFailureSource(DefaultParams).IsEmpty());
	FOpUnaryRejectionParams InvalidEnum;
	InvalidEnum.Category = static_cast<EOpUnaryRejectionCategory>(5);
	CHECK(Generator.BuildUnaryFailureSource(InvalidEnum).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-UNARY-REJECTION-"))) == (40));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (40));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpUnaryRejectionGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpUnaryRejectionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

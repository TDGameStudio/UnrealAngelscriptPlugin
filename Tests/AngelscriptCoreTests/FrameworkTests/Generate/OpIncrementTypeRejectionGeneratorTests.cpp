#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpIncrementTypeRejectionGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-INCREMENT-TYPE-REJECTION-LOCAL-PRE_INCREMENT");
	static constexpr const TCHAR* ForeignCaseId =
		TEXT("LANG-OP-INCREMENT-TARGET-REJECTION-CONST_INVALID-PRE_INCREMENT-INT");

	static FString IndependentNeedle(const TCHAR* Category, const TCHAR* Operator)
	{
		const bool bPrefix = FCString::Strcmp(Operator, TEXT("PRE_INCREMENT")) == 0
			|| FCString::Strcmp(Operator, TEXT("PRE_DECREMENT")) == 0;
		const TCHAR* const Token = (FCString::Strcmp(Operator, TEXT("PRE_INCREMENT")) == 0
			|| FCString::Strcmp(Operator, TEXT("POST_INCREMENT")) == 0)
			? TEXT("++")
			: TEXT("--");
		if (FCString::Strcmp(Category, TEXT("FIELD")) == 0)
		{
			return bPrefix ? FString::Printf(TEXT("%sOwner.Value; // INCREMENT_CAUSE"), Token)
				: FString::Printf(TEXT("Owner.Value%s; // INCREMENT_CAUSE"), Token);
		}
		if (FCString::Strcmp(Category, TEXT("PROPERTY")) == 0)
		{
			return TEXT("FIncrementProperty_bool Owner = MakeIncrementProperty_bool();");
		}
		return bPrefix ? FString::Printf(TEXT("%sValue; // INCREMENT_CAUSE"), Token)
			: FString::Printf(TEXT("Value%s; // INCREMENT_CAUSE"), Token);
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kCategories[] = {TEXT("LOCAL"), TEXT("FIELD"), TEXT("PROPERTY"), TEXT("ALIAS")};
		static const TCHAR* const kOperators[] = {
			TEXT("PRE_INCREMENT"), TEXT("POST_INCREMENT"), TEXT("PRE_DECREMENT"), TEXT("POST_DECREMENT")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(16);
		for (int32 Index = 0; Index < 16; ++Index)
		{
			const TCHAR* const Category = kCategories[Index / 4];
			const TCHAR* const Operator = kOperators[Index % 4];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-OP-INCREMENT-TYPE-REJECTION-%s-%s"), Category, Operator);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Needle = IndependentNeedle(Category, Operator);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpIncrementTypeRejectionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpIncrementTypeRejectionGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpIncrementTypeRejectionCategory;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpIncrementTypeRejectionGenerator;
	using AngelscriptTest::Generate::FOpIncrementTypeRejectionParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpIncrementTypeRejectionGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-INCREMENT-TYPE-REJECTION"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpIncrementTypeRejectionLocalPreIncrement"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpIncrementTypeRejectionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpIncrementTypeRejectionGenerator dump path=%s cases=16 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (0));
	CHECK((Aggregate) == (FString()));
	REQUIRE((Cases.Num()) == (16));
	REQUIRE((RejectIds.Num()) == (16));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpIncrementTypeRejectionGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString()));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
		CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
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

	FOpIncrementTypeRejectionParams DefaultParams;
	CHECK(Generator.BuildBoolRejectionSource(DefaultParams).Contains(TEXT("int Entry()")));
	FOpIncrementTypeRejectionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildBoolRejectionSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildBoolRejectionSource(ProbeParams).IsEmpty());
	DefaultParams.Category = static_cast<EOpIncrementTypeRejectionCategory>(4);
	CHECK(Generator.BuildBoolRejectionSource(DefaultParams).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-INCREMENT-TYPE-REJECTION-"))) == (16));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (16));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpIncrementTypeRejectionGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpIncrementTypeRejectionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

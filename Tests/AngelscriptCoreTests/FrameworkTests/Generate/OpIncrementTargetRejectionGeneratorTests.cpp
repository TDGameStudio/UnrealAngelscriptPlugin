#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpIncrementTargetRejectionGenerator.h"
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
		FString TypeName;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-INCREMENT-TARGET-REJECTION-CONST_INVALID-PRE_INCREMENT-INT");
	static constexpr const TCHAR* ForeignCaseId =
		TEXT("LANG-OP-INCREMENT-LOCAL-BEFORE-PRE_INCREMENT-INT");

	static FString IndependentType(const TCHAR* Type)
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
			return TEXT("float32");
		}
		if (FCString::Strcmp(Type, TEXT("FLOAT64")) == 0)
		{
			return TEXT("double");
		}
		return TEXT("int");
	}

	static FString IndependentNeedle(const TCHAR* Target, const TCHAR* Operator)
	{
		const bool bPrefix = FCString::Strcmp(Operator, TEXT("PRE_INCREMENT")) == 0
			|| FCString::Strcmp(Operator, TEXT("PRE_DECREMENT")) == 0;
		const TCHAR* const Token = (FCString::Strcmp(Operator, TEXT("PRE_INCREMENT")) == 0
			|| FCString::Strcmp(Operator, TEXT("POST_INCREMENT")) == 0)
			? TEXT("++")
			: TEXT("--");
		if (FCString::Strcmp(Target, TEXT("CONST_INVALID")) == 0)
		{
			return bPrefix ? FString::Printf(TEXT("%sValue; // INCREMENT_CAUSE"), Token)
				: FString::Printf(TEXT("Value%s; // INCREMENT_CAUSE"), Token);
		}
		return TEXT("MakeRejectedIncrementTemporary(Input)");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kTargets[] = {TEXT("CONST_INVALID"), TEXT("TEMPORARY_INVALID")};
		static const TCHAR* const kOperators[] = {
			TEXT("PRE_INCREMENT"), TEXT("POST_INCREMENT"), TEXT("PRE_DECREMENT"), TEXT("POST_DECREMENT")};
		static const TCHAR* const kTypes[] = {
			TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"), TEXT("UINT8"),
			TEXT("UINT16"), TEXT("UINT"), TEXT("UINT64"), TEXT("FLOAT32"), TEXT("FLOAT64")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(80);
		for (int32 Index = 0; Index < 80; ++Index)
		{
			const TCHAR* const Target = kTargets[Index / 40];
			const TCHAR* const Operator = kOperators[(Index / 10) % 4];
			const TCHAR* const Type = kTypes[Index % 10];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-INCREMENT-TARGET-REJECTION-%s-%s-%s"), Target, Operator, Type);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Needle = IndependentNeedle(Target, Operator);
			Cell.TypeName = IndependentType(Type);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpIncrementTargetRejectionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpIncrementTargetRejectionGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpIncrementTargetRejectionTarget;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpIncrementTargetRejectionGenerator;
	using AngelscriptTest::Generate::FOpIncrementTargetRejectionParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpIncrementTargetRejectionGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-INCREMENT-TARGET-REJECTION"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpIncrementTargetRejectionConstInvalidPreIncrementInt"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpIncrementTargetRejectionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpIncrementTargetRejectionGenerator dump path=%s cases=80 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (0));
	CHECK((Aggregate) == (FString()));
	REQUIRE((Cases.Num()) == (80));
	REQUIRE((RejectIds.Num()) == (80));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpIncrementTargetRejectionGenerator/RepresentativeSources.as"));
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
		const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
		CHECK(RejectSource.Contains(Expected.Needle));
		CHECK(RejectSource.Contains(Expected.TypeName));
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

	FOpIncrementTargetRejectionParams DefaultParams;
	CHECK(Generator.BuildTargetRejectionSource(DefaultParams).Contains(TEXT("int Entry()")));
	FOpIncrementTargetRejectionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildTargetRejectionSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildTargetRejectionSource(ProbeParams).IsEmpty());
	DefaultParams.Target = static_cast<EOpIncrementTargetRejectionTarget>(2);
	CHECK(Generator.BuildTargetRejectionSource(DefaultParams).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-INCREMENT-TARGET-REJECTION-"))) == (80));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (80));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpIncrementTargetRejectionGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpIncrementTargetRejectionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

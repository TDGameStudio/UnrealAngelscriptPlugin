#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpOverloadDuplicateDeclarationGenerator.h"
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
		FString MethodNeedle;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-OVERLOAD-DUPLICATE-DECLARATION-DUPLICATE-UNARY");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-OP-NUMERIC-BINARY-INT-ADD-INT-ZERO");

	static const TCHAR* FamilyToken(const int32 Index)
	{
		static const TCHAR* const kTokens[] = {
			TEXT("UNARY"), TEXT("BINARY"), TEXT("COMPARISON"), TEXT("INDEX"),
			TEXT("CALL"), TEXT("CONVERSION"), TEXT("ASSIGNMENT")};
		return kTokens[Index];
	}

	static const TCHAR* MethodNeedle(const int32 Index)
	{
		static const TCHAR* const kMethods[] = {
			TEXT("opNeg"), TEXT("opAdd"), TEXT("opEquals"), TEXT("opIndex"),
			TEXT("opCall"), TEXT("opImplConv"), TEXT("opAssign")};
		return kMethods[Index];
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		TArray<FExpectedCell> Cells;
		Cells.SetNum(7);
		for (int32 Index = 0; Index < 7; ++Index)
		{
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-OVERLOAD-DUPLICATE-DECLARATION-DUPLICATE-%s"),
				FamilyToken(Index));
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.MethodNeedle = MethodNeedle(Index);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpOverloadDuplicateDeclarationGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpOverloadDuplicateDeclarationGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpOverloadDuplicateDeclarationFamily;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpOverloadDuplicateDeclarationGenerator;
	using AngelscriptTest::Generate::FOpOverloadDuplicateDeclarationParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpOverloadDuplicateDeclarationGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-OVERLOAD-DUPLICATE-DECLARATION"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpOverloadDuplicateDeclarationDuplicateUnary"))));

	int32 CaseCount = -1;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpOverloadDuplicateDeclarationGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpOverloadDuplicateDeclarationGenerator dump path=%s cases=7 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (0));
	CHECK(Aggregate.IsEmpty());
	CHECK((RepeatAggregate) == (Aggregate));
	REQUIRE((Cases.Num()) == (7));
	REQUIRE((RejectIds.Num()) == (7));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpOverloadDuplicateDeclarationGenerator/RepresentativeSources.as"));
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
		CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
		CHECK(RejectSource.Contains(Expected.MethodNeedle));
		CHECK(RejectSource.Contains(TEXT("OP_OVERLOAD_DUPLICATE_CAUSE")));
		CHECK((CountOccurrences(RejectSource, Expected.MethodNeedle)) == (2));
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

	FOpOverloadDuplicateDeclarationParams DefaultParams;
	const FString DefaultSingle = Generator.BuildDuplicateSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK(DefaultSingle.Contains(TEXT("opNeg")));
	FOpOverloadDuplicateDeclarationParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildDuplicateSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildDuplicateSource(ProbeParams).IsEmpty());
	ProbeParams.FunctionName.Reset();
	ProbeParams.Family = static_cast<EOpOverloadDuplicateDeclarationFamily>(7);
	CHECK(Generator.BuildDuplicateSource(ProbeParams).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-OVERLOAD-DUPLICATE-DECLARATION-"))) == (7));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (7));
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
	}
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpOverloadDuplicateDeclarationGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpOverloadDuplicateDeclarationGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

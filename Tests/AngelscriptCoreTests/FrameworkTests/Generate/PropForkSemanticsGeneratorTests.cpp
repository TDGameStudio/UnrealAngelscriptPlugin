#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestPropForkSemanticsGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-PROP-FORK-SEMANTICS-DIRECT_METHOD-READ_WRITE_INDEXED");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kFamilies[] = {
			TEXT("SCRIPT_DECORATOR"), TEXT("SCRIPT_DECORATOR"), TEXT("SCRIPT_DECORATOR"), TEXT("SCRIPT_DECORATOR"),
			TEXT("NATIVE_REGISTRATION"), TEXT("NATIVE_REGISTRATION"), TEXT("NATIVE_REGISTRATION"),
			TEXT("NATIVE_REGISTRATION"),
			TEXT("AUTOMATIC_ACCESS"), TEXT("AUTOMATIC_ACCESS"), TEXT("AUTOMATIC_ACCESS"), TEXT("AUTOMATIC_ACCESS"),
			TEXT("DIRECT_METHOD")};
		static const TCHAR* const kVariants[] = {
			TEXT("GETTER"), TEXT("SETTER"), TEXT("INDEXED_GETTER"), TEXT("INDEXED_SETTER"),
			TEXT("GETTER"), TEXT("SETTER"), TEXT("INDEXED_GETTER"), TEXT("INDEXED_SETTER"),
			TEXT("READ"), TEXT("WRITE"), TEXT("INDEXED_READ"), TEXT("INDEXED_WRITE"),
			TEXT("READ_WRITE_INDEXED")};
		static const TCHAR* const kNeedles[] = {
			TEXT("int get_Value() property"),
			TEXT("void set_Value(int Value) property"),
			TEXT("int get_Value(int Index) property"),
			TEXT("void set_Value(int Index, int Value) property"),
			TEXT("int get_Value() const property"),
			TEXT("void set_Value(int Value) property"),
			TEXT("int get_Value(int Index) const property"),
			TEXT("void set_Value(int Index, int Value) property"),
			TEXT("return Receiver.Value;"),
			TEXT("Receiver.Value = 41;"),
			TEXT("return Receiver.Value[2];"),
			TEXT("Receiver.Value[2] = 41;"),
			TEXT("return Receiver.GetValue() + Receiver.GetIndexedValue(2);")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(13);
		for (int32 Index = 0; Index < 13; ++Index)
		{
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-PROP-FORK-SEMANTICS-%s-%s"), kFamilies[Index], kVariants[Index]);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Needle = kNeedles[Index];
			Cell.bReject = FCString::Strcmp(kFamilies[Index], TEXT("DIRECT_METHOD")) != 0;
			Cell.Expected = Cell.bReject ? 0 : 88;
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.PropForkSemanticsGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][PropForkSemanticsGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EPropForkSemanticsFamily;
	using AngelscriptTest::Generate::EPropForkSemanticsVariant;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FPropForkSemanticsGenerator;
	using AngelscriptTest::Generate::FPropForkSemanticsParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FPropForkSemanticsGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-PROP-FORK-SEMANTICS"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangPropForkSemanticsDirectMethodReadWriteIndexed"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("PropForkSemanticsGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("PropForkSemanticsGenerator dump path=%s cases=13 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (1));
	REQUIRE((Cases.Num()) == (13));
	REQUIRE((RejectIds.Num()) == (12));

	int32 RejectCount = 0;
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
			FString RejectBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, RejectBody));
			if (Expected.Needle.Contains(TEXT("Receiver.Value")))
			{
				CHECK(RejectBody.Contains(Expected.Needle));
			}
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (88));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (88));
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
	}
	CHECK((RejectCount) == (12));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangPropForkSemanticsDirectMethodReadWriteIndexed()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangPropForkSemanticsScriptDecorator")));

	FPropForkSemanticsParams DefaultParams;
	CHECK(Generator.BuildDirectMethodSource(DefaultParams).IsEmpty());
	FPropForkSemanticsParams ProbeParams;
	ProbeParams.Family = EPropForkSemanticsFamily::DirectMethod;
	ProbeParams.Variant = EPropForkSemanticsVariant::ReadWriteIndexed;
	CHECK(Generator.BuildDirectMethodSource(ProbeParams).Contains(TEXT("int Entry()")));
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildDirectMethodSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/PropForkSemanticsGenerator/RepresentativeSources.as"));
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
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FPropForkSemanticsParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildDirectMethodSource(InvalidName).IsEmpty());
	FPropForkSemanticsParams InvalidEnum = ProbeParams;
	InvalidEnum.Family = static_cast<EPropForkSemanticsFamily>(4);
	CHECK(Generator.BuildDirectMethodSource(InvalidEnum).IsEmpty());
	FPropForkSemanticsParams Mismatch = ProbeParams;
	Mismatch.Family = EPropForkSemanticsFamily::ScriptDecorator;
	Mismatch.Variant = EPropForkSemanticsVariant::ReadWriteIndexed;
	CHECK(Generator.BuildDirectMethodSource(Mismatch).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-PROP-FORK-SEMANTICS-"))) == (13));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (12));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/PropForkSemanticsGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("PropForkSemanticsGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestFnReturnGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace FnReturnGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString Needle;
	int32 Expected = 0;
	bool bFault = false;
	bool bReject = false;
	bool bHost = false;
	bool bLimited = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-FN-RETURN-DIRECT-VOID");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

static int32 IndependentExpected(const TCHAR* Type)
{
	if (FCString::Strcmp(Type, TEXT("BOOL")) == 0 || FCString::Strcmp(Type, TEXT("ENUM")) == 0)
	{
		return 1;
	}
	if (FCString::Strcmp(Type, TEXT("VOID")) == 0
		|| FCString::Strcmp(Type, TEXT("FLOAT32")) == 0
		|| FCString::Strcmp(Type, TEXT("FLOAT64")) == 0
		|| FCString::Strcmp(Type, TEXT("NULL_REFERENCE")) == 0)
	{
		return 0;
	}
	return 7;
}

static FString IndependentNeedle(const TCHAR* Path, const TCHAR* Type)
{
	if (FCString::Strcmp(Path, TEXT("IF_ELSE")) == 0)
	{
		return TEXT("bool bTakeFirst = true;");
	}
	if (FCString::Strcmp(Path, TEXT("SWITCH")) == 0)
	{
		return TEXT("switch (Selector)");
	}
	if (FCString::Strcmp(Path, TEXT("EARLY")) == 0)
	{
		return TEXT("if (true)");
	}
	if (FCString::Strcmp(Path, TEXT("RECURSIVE_BASE")) == 0)
	{
		return TEXT("_Recursive(int Depth)");
	}
	if (FCString::Strcmp(Path, TEXT("EXCEPTION")) == 0)
	{
		return TEXT("int Crash = 1 / Zero;");
	}
	if (FCString::Strcmp(Path, TEXT("MISSING_INVALID")) == 0)
	{
		return TEXT("int Marker = 1;");
	}
	if (FCString::Strcmp(Path, TEXT("INCOMPATIBLE_INVALID")) == 0)
	{
		if (FCString::Strcmp(Type, TEXT("VOID")) == 0)
		{
			return TEXT("return 1;");
		}
		if (FCString::Strcmp(Type, TEXT("SCRIPT_VALUE")) == 0
			|| FCString::Strcmp(Type, TEXT("SCRIPT_REFERENCE")) == 0
			|| FCString::Strcmp(Type, TEXT("NULL_REFERENCE")) == 0)
		{
			return TEXT("return 7;");
		}
		return TEXT("return FScriptCaseValue(7);");
	}
	if (FCString::Strcmp(Type, TEXT("VOID")) == 0)
	{
		return TEXT("return;");
	}
	if (FCString::Strcmp(Type, TEXT("FLOAT32")) == 0)
	{
		return TEXT("return 7.25f;");
	}
	if (FCString::Strcmp(Type, TEXT("FLOAT64")) == 0)
	{
		return TEXT("return 7.5;");
	}
	if (FCString::Strcmp(Type, TEXT("INT8")) == 0)
	{
		return TEXT("return int8(7);");
	}
	if (FCString::Strcmp(Type, TEXT("INT16")) == 0)
	{
		return TEXT("return int16(7);");
	}
	if (FCString::Strcmp(Type, TEXT("INT64")) == 0)
	{
		return TEXT("return int64(7);");
	}
	if (FCString::Strcmp(Type, TEXT("UINT8")) == 0)
	{
		return TEXT("return uint8(7);");
	}
	if (FCString::Strcmp(Type, TEXT("UINT16")) == 0)
	{
		return TEXT("return uint16(7);");
	}
	if (FCString::Strcmp(Type, TEXT("UINT")) == 0)
	{
		return TEXT("return uint(7);");
	}
	if (FCString::Strcmp(Type, TEXT("UINT64")) == 0)
	{
		return TEXT("return uint64(7);");
	}
	if (FCString::Strcmp(Type, TEXT("BOOL")) == 0)
	{
		return TEXT("return true;");
	}
	if (FCString::Strcmp(Type, TEXT("ENUM")) == 0)
	{
		return TEXT("ENativeCaseEnum::One");
	}
	if (FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0)
	{
		return TEXT("NativeCaseAlias(7)");
	}
	if (FCString::Strcmp(Type, TEXT("SCRIPT_VALUE")) == 0)
	{
		return TEXT("FScriptCaseValue(7)");
	}
	if (FCString::Strcmp(Type, TEXT("NULL_REFERENCE")) == 0)
	{
		return TEXT("return nullptr;");
	}
	if (FCString::Strcmp(Type, TEXT("SCRIPT_REFERENCE")) == 0)
	{
		return TEXT("FScriptCaseReference()");
	}
	return TEXT("return 7;");
}

static bool HasExtractableEntry(const FString& Source, const FString& EntryName)
{
	const FString Header = FString::Printf(TEXT("int %s()"), *EntryName);
	return Source.StartsWith(Header) || Source.Contains(TEXT("\n") + Header);
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kPaths[] = {
		TEXT("DIRECT"), TEXT("IF_ELSE"), TEXT("SWITCH"), TEXT("EARLY"),
		TEXT("RECURSIVE_BASE"), TEXT("EXCEPTION"), TEXT("MISSING_INVALID"), TEXT("INCOMPATIBLE_INVALID")};
	static const TCHAR* const kTypes[] = {
		TEXT("VOID"), TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"),
		TEXT("UINT8"), TEXT("UINT16"), TEXT("UINT"), TEXT("UINT64"),
		TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("BOOL"), TEXT("ENUM"),
		TEXT("TYPEDEF"), TEXT("SCRIPT_VALUE"), TEXT("SCRIPT_REFERENCE"), TEXT("NULL_REFERENCE")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(136);
	for (int32 Index = 0; Index < 136; ++Index)
	{
		const TCHAR* const Path = kPaths[Index / 17];
		const TCHAR* const Type = kTypes[Index % 17];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-FN-RETURN-%s-%s"), Path, Type);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = FCString::Strcmp(Path, TEXT("INCOMPATIBLE_INVALID")) == 0
			|| (FCString::Strcmp(Path, TEXT("MISSING_INVALID")) == 0 && FCString::Strcmp(Type, TEXT("VOID")) != 0);
		Cell.bFault = !Cell.bReject && FCString::Strcmp(Path, TEXT("EXCEPTION")) == 0;
		Cell.Expected = (Cell.bReject || Cell.bFault) ? 0 : IndependentExpected(Type);
		Cell.Needle = IndependentNeedle(Path, Type);
		Cell.bHost = FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0;
		Cell.bLimited = FCString::Strcmp(Type, TEXT("FLOAT32")) == 0
			|| FCString::Strcmp(Type, TEXT("FLOAT64")) == 0;
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.FnReturnGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][FnReturnGenerator]")
{
	using namespace FnReturnGeneratorTestHelpers;

	using AngelscriptTest::Generate::EFnReturnPath;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FFnReturnGenerator;
	using AngelscriptTest::Generate::FFnReturnParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FFnReturnGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-FN-RETURN")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangFnReturnDirectVoid")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("FnReturnGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("FnReturnGenerator dump path=%s cases=136 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 103);
	REQUIRE(Cases.Num() == 136);
	CHECK(RejectIds.Num() == 33);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(CountOccurrences(Aggregate, TEXT("enum ENativeCaseEnum")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/FnReturnGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 FaultCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK(Cases[Index].EntryDeclaration == FString());
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.Needle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			if (HasExtractableEntry(Representative, Expected.EntryName))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			if (Expected.bFault)
			{
				++FaultCount;
				CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
				CHECK(Cases[Index].ExpectedException == FString(TEXT("Divide by zero")));
				CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
				CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			}
			else
			{
				CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
				CHECK(Cases[Index].ExpectedReturn.IsSet());
				CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
				CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
				CHECK(Cases[Index].bLimitedObservation == Expected.bLimited);
			}
			CHECK(Cases[Index].Execution == (Expected.bHost
				? EGeneratedCaseExecution::RequiresHostSetup
				: EGeneratedCaseExecution::Standalone));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			const FString Isolated = Generator.BuildCaseSource(Expected.CaseId);
			CHECK(Isolated.Contains(Expected.Needle));
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			if (HasExtractableEntry(Representative, Expected.EntryName))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 33);
	CHECK(FaultCount == 17);
	CHECK(Cases[0].ExpectedReturn.IsSet());
	CHECK(Cases[0].ExpectedReturn.Get(MIN_int32) == 0);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(Generator.BuildCaseSource(ProbeCaseId) == OwnedCase);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangFnReturnDirectVoid()")));

	FFnReturnParams DefaultParams;
	CHECK(Generator.BuildReturnSource(DefaultParams).Contains(TEXT("int Entry()")));
	FFnReturnParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildReturnSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildReturnSource(ProbeParams).Contains(TEXT("int Entry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildReturnSource(ProbeParams).IsEmpty());
	FFnReturnParams InvalidEnum = DefaultParams;
	InvalidEnum.Path = static_cast<EFnReturnPath>(8);
	CHECK(Generator.BuildReturnSource(InvalidEnum).IsEmpty());
	FFnReturnParams RejectParams = DefaultParams;
	RejectParams.Path = EFnReturnPath::IncompatibleInvalid;
	CHECK(Generator.BuildReturnSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.BuildRejectSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == 0);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-FN-RETURN-")) == 136);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 33);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		if (!Expected.bReject)
		{
			FString AggregateBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
			CHECK(DumpBody == AggregateBody);
		}
	}
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/FnReturnGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("FnReturnGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

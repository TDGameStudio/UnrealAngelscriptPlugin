#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestConvEnumAliasGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ConvEnumAliasGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString FormNeedle;
	FString LiteralNeedle;
	bool bReject = false;
};

static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-CONV-ENUM-ALIAS-ENUM-ENUM-ASSIGNMENT-ZERO");
static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CONV-BOOL-CONTEXT-BOOL-IF-ZERO");

static bool IndependentReject(const TCHAR* Source, const TCHAR* Target, const TCHAR* Form)
{
	const bool bAlias = FString(Source).StartsWith(TEXT("ALIAS_"));
	if (bAlias && FCString::Strcmp(Target, TEXT("ENUM")) == 0
		&& FCString::Strcmp(Form, TEXT("EXPLICIT_CAST")) != 0)
	{
		return true;
	}
	return FCString::Strcmp(Source, TEXT("ENUM")) == 0
		&& FCString::Strcmp(Target, TEXT("ENUM")) == 0
		&& FCString::Strcmp(Form, TEXT("PROMOTION")) == 0;
}

static int64 IndependentDeclared(const TCHAR* Value)
{
	if (FCString::Strcmp(Value, TEXT("ZERO")) == 0)
	{
		return 0;
	}
	if (FCString::Strcmp(Value, TEXT("ONE")) == 0)
	{
		return 1;
	}
	if (FCString::Strcmp(Value, TEXT("NEGATIVE")) == 0)
	{
		return -1;
	}
	return FCString::Strcmp(Value, TEXT("NEAR_MIN")) == 0 ? -126 : 126;
}

static int64 IndependentSourceValue(const TCHAR* Source, const TCHAR* Value)
{
	const int64 Declared = IndependentDeclared(Value);
	if (FCString::Strcmp(Source, TEXT("ALIAS_UINT")) == 0)
	{
		return static_cast<int64>(static_cast<uint32>(Declared));
	}
	if (FCString::Strcmp(Source, TEXT("ALIAS_UINT64")) == 0)
	{
		return static_cast<int64>(static_cast<uint64>(Declared));
	}
	return Declared;
}

static uint64 IndependentNormalizeUnsigned(const int64 Value, const uint8 Width)
{
	const uint64 Mask = Width == 8 ? MAX_uint64 : ((uint64(1) << (Width * 8)) - 1);
	return static_cast<uint64>(Value) & Mask;
}

static int64 IndependentNormalizeSigned(const int64 Value, const uint8 Width)
{
	const uint64 UnsignedValue = IndependentNormalizeUnsigned(Value, Width);
	if (Width == 8)
	{
		return static_cast<int64>(UnsignedValue);
	}
	const uint64 SignBit = uint64(1) << (Width * 8 - 1);
	if ((UnsignedValue & SignBit) == 0)
	{
		return static_cast<int64>(UnsignedValue);
	}
	return static_cast<int64>(UnsignedValue | ~((uint64(1) << (Width * 8)) - 1));
}

static FString IndependentLiteral(const TCHAR* Source, const TCHAR* Target, const TCHAR* Value)
{
	if (FCString::Strcmp(Target, TEXT("ENUM")) == 0)
	{
		if (FCString::Strcmp(Value, TEXT("ZERO")) == 0)
		{
			return TEXT("EConversionEnum::Zero");
		}
		if (FCString::Strcmp(Value, TEXT("ONE")) == 0)
		{
			return TEXT("EConversionEnum::One");
		}
		if (FCString::Strcmp(Value, TEXT("NEGATIVE")) == 0)
		{
			return TEXT("EConversionEnum::Negative");
		}
		return FCString::Strcmp(Value, TEXT("NEAR_MIN")) == 0
			? TEXT("EConversionEnum::NearMinimum")
			: TEXT("EConversionEnum::NearMaximum");
	}
	const int64 SourceValue = IndependentSourceValue(Source, Value);
	if (FCString::Strcmp(Target, TEXT("FLOAT64")) == 0)
	{
		const double Floating = FCString::Strcmp(Source, TEXT("ALIAS_UINT64")) == 0
			? static_cast<double>(static_cast<uint64>(SourceValue))
			: static_cast<double>(SourceValue);
		return FString::Printf(TEXT("%.17g"), Floating);
	}
	if (FCString::Strcmp(Target, TEXT("UINT")) == 0)
	{
		return LexToString(IndependentNormalizeUnsigned(SourceValue, 4));
	}
	if (FCString::Strcmp(Target, TEXT("UINT64")) == 0)
	{
		return LexToString(IndependentNormalizeUnsigned(SourceValue, 8));
	}
	if (FCString::Strcmp(Target, TEXT("INT8")) == 0)
	{
		return LexToString(IndependentNormalizeSigned(SourceValue, 1));
	}
	if (FCString::Strcmp(Target, TEXT("INT64")) == 0)
	{
		return LexToString(IndependentNormalizeSigned(SourceValue, 8));
	}
	return LexToString(IndependentNormalizeSigned(SourceValue, 4));
}

static FString IndependentFormNeedle(const TCHAR* Form, const TCHAR* Target)
{
	if (FCString::Strcmp(Form, TEXT("ASSIGNMENT")) == 0)
	{
		return TEXT("Converted = SourceValue;");
	}
	if (FCString::Strcmp(Form, TEXT("INITIALIZER")) == 0)
	{
		return TEXT("Converted = SourceValue;");
	}
	if (FCString::Strcmp(Form, TEXT("ARGUMENT")) == 0)
	{
		return TEXT("PassEnumAliasTarget");
	}
	if (FCString::Strcmp(Form, TEXT("RETURN")) == 0)
	{
		return TEXT("ReturnEnumAliasTarget");
	}
	if (FCString::Strcmp(Form, TEXT("PROMOTION")) == 0)
	{
		return FString::Printf(TEXT("SourceValue + %s(0)"),
			FCString::Strcmp(Target, TEXT("ENUM")) == 0 ? TEXT("EConversionEnum")
			: FCString::Strcmp(Target, TEXT("FLOAT64")) == 0 ? TEXT("float")
			: FCString::Strcmp(Target, TEXT("INT8")) == 0 ? TEXT("int8")
			: FCString::Strcmp(Target, TEXT("INT64")) == 0 ? TEXT("int64")
			: FCString::Strcmp(Target, TEXT("UINT")) == 0 ? TEXT("uint")
			: FCString::Strcmp(Target, TEXT("UINT64")) == 0 ? TEXT("uint64")
			: TEXT("int"));
	}
	return TEXT("(SourceValue);");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kSources[] = {
		TEXT("ENUM"), TEXT("ALIAS_INT8"), TEXT("ALIAS_INT"), TEXT("ALIAS_INT64"), TEXT("ALIAS_UINT"),
		TEXT("ALIAS_UINT64")};
	static const TCHAR* const kTargets[] = {
		TEXT("ENUM"), TEXT("INT8"), TEXT("INT"), TEXT("INT64"), TEXT("UINT"), TEXT("UINT64"), TEXT("FLOAT64")};
	static const TCHAR* const kForms[] = {
		TEXT("ASSIGNMENT"), TEXT("INITIALIZER"), TEXT("ARGUMENT"), TEXT("RETURN"), TEXT("PROMOTION"),
		TEXT("EXPLICIT_CAST")};
	static const TCHAR* const kValues[] = {
		TEXT("ZERO"), TEXT("ONE"), TEXT("NEGATIVE"), TEXT("NEAR_MIN"), TEXT("NEAR_MAX")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(1260);
	for (int32 Index = 0; Index < 1260; ++Index)
	{
		const TCHAR* const Source = kSources[Index / 210];
		const TCHAR* const Target = kTargets[(Index / 30) % 7];
		const TCHAR* const Form = kForms[(Index / 5) % 6];
		const TCHAR* const Value = kValues[Index % 5];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(TEXT("LANG-CONV-ENUM-ALIAS-%s-%s-%s-%s"), Source, Target, Form, Value);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = IndependentReject(Source, Target, Form);
		Cell.FormNeedle = IndependentFormNeedle(Form, Target);
		Cell.LiteralNeedle = IndependentLiteral(Source, Target, Value);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ConvEnumAliasGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ConvEnumAliasGenerator]")
{
	using namespace ConvEnumAliasGeneratorTestHelpers;

	using AngelscriptTest::Generate::EConvEnumAliasForm;
	using AngelscriptTest::Generate::EConvEnumAliasSource;
	using AngelscriptTest::Generate::EConvEnumAliasTarget;
	using AngelscriptTest::Generate::EConvEnumAliasValue;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FConvEnumAliasGenerator;
	using AngelscriptTest::Generate::FConvEnumAliasParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FConvEnumAliasGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CONV-ENUM-ALIAS")));
	CHECK(MakeCanonicalEntryName(ProbeCaseId) == FString(TEXT("EntryLangConvEnumAliasEnumEnumAssignmentZero")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ConvEnumAliasGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ConvEnumAliasGenerator dump path=%s cases=1260 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 1130);
	REQUIRE(Cases.Num() == 1260);
	CHECK(RejectIds.Num() == 130);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(CountOccurrences(Aggregate, TEXT("enum EConversionEnum")) == 1);

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/ConvEnumAliasGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK(Cases[Index].CaseId == Expected.CaseId);
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK(Cases[Index].EntryDeclaration == FString());
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Generator.GetExpected(Expected.CaseId) == 0);
			CHECK(RejectIds.Contains(Expected.CaseId));
			const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
			CHECK(RejectSource.Contains(Expected.FormNeedle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
			if (Representative.Contains(Expected.EntryName))
			{
				FString GeneratedBody;
				CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == 1);
			CHECK(Generator.GetExpected(Expected.CaseId) == 1);
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.FormNeedle));
			CHECK(GeneratedBody.Contains(Expected.LiteralNeedle));
			CHECK(GeneratedBody.Contains(TEXT("ActualValue == ExpectedValue ? 1 : 0;")));
			if (Representative.Contains(Expected.EntryName))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK(GeneratedBody == GoldBody);
			}
		}
	}
	CHECK(RejectCount == 130);

	FConvEnumAliasParams DefaultParams;
	CHECK(Generator.BuildEnumAliasConversionSource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildEnumAliasConversionSource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildEnumAliasConversionSource(DefaultParams).IsEmpty());
	FConvEnumAliasParams RejectParams;
	RejectParams.Source = EConvEnumAliasSource::AliasInt8;
	CHECK(Generator.BuildEnumAliasConversionSource(RejectParams).IsEmpty());
	FConvEnumAliasParams InvalidEnum = DefaultParams;
	InvalidEnum.FunctionName.Reset();
	InvalidEnum.Form = static_cast<EConvEnumAliasForm>(6);
	CHECK(Generator.BuildEnumAliasConversionSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);

	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CONV-ENUM-ALIAS-")) == 1260);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 130);
	CHECK(Generator.BuildDumpSource() == Dump);
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ConvEnumAliasGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ConvEnumAliasGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

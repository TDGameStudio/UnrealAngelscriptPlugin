#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpIncrementGenerator.h"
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
		FString TypeName;
		FString OperatorNeedle;
		int32 Expected = 0;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-INCREMENT-LOCAL-BEFORE-PRE_INCREMENT-INT");
	static constexpr const TCHAR* ForeignCaseId =
		TEXT("LANG-OP-FAILURE-INVALID_SHIFT_COUNT-DIAGNOSTIC_OR_EXCEPTION-FRESH_MODULE");

	static bool IndependentIncrement(const TCHAR* Operator)
	{
		return FCString::Strcmp(Operator, TEXT("PRE_INCREMENT")) == 0
			|| FCString::Strcmp(Operator, TEXT("POST_INCREMENT")) == 0;
	}

	static bool IndependentPrefix(const TCHAR* Operator)
	{
		return FCString::Strcmp(Operator, TEXT("PRE_INCREMENT")) == 0
			|| FCString::Strcmp(Operator, TEXT("PRE_DECREMENT")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Observation, const TCHAR* Operator)
	{
		const int32 Initial = 12;
		const int32 Final = IndependentIncrement(Operator) ? 13 : 11;
		if (FCString::Strcmp(Observation, TEXT("BEFORE")) == 0)
		{
			return Initial;
		}
		if (FCString::Strcmp(Observation, TEXT("EXPRESSION_RESULT")) == 0)
		{
			return IndependentPrefix(Operator) ? Final : Initial;
		}
		return Final;
	}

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

	static FString IndependentOperatorNeedle(const TCHAR* Category, const TCHAR* Operator)
	{
		const bool bPrefix = IndependentPrefix(Operator);
		const bool bIncrement = IndependentIncrement(Operator);
		const TCHAR* const Token = bIncrement ? TEXT("++") : TEXT("--");
		if (FCString::Strcmp(Category, TEXT("FIELD")) == 0)
		{
			return bPrefix ? FString::Printf(TEXT("%sOwner.Value"), Token) : FString::Printf(TEXT("Owner.Value%s"), Token);
		}
		if (FCString::Strcmp(Category, TEXT("PROPERTY")) == 0)
		{
			return bPrefix ? FString::Printf(TEXT("%sUpdated"), Token) : FString::Printf(TEXT("Updated%s"), Token);
		}
		if (FCString::Strcmp(Category, TEXT("ALIAS")) == 0)
		{
			if (FCString::Strcmp(Operator, TEXT("PRE_INCREMENT")) == 0)
			{
				return TEXT("ApplyPreIncrementAlias_");
			}
			if (FCString::Strcmp(Operator, TEXT("POST_INCREMENT")) == 0)
			{
				return TEXT("ApplyPostIncrementAlias_");
			}
			if (FCString::Strcmp(Operator, TEXT("PRE_DECREMENT")) == 0)
			{
				return TEXT("ApplyPreDecrementAlias_");
			}
			return TEXT("ApplyPostDecrementAlias_");
		}
		return bPrefix ? FString::Printf(TEXT("%sValue"), Token) : FString::Printf(TEXT("Value%s"), Token);
	}

	static bool HasExtractableEntry(const FString& Source, const FString& EntryName)
	{
		const FString Header = FString::Printf(TEXT("int %s()"), *EntryName);
		return Source.StartsWith(Header) || Source.Contains(TEXT("\n") + Header);
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kCategories[] = {TEXT("LOCAL"), TEXT("FIELD"), TEXT("PROPERTY"), TEXT("ALIAS")};
		static const TCHAR* const kObservations[] = {TEXT("BEFORE"), TEXT("EXPRESSION_RESULT"), TEXT("AFTER")};
		static const TCHAR* const kOperators[] = {
			TEXT("PRE_INCREMENT"), TEXT("POST_INCREMENT"), TEXT("PRE_DECREMENT"), TEXT("POST_DECREMENT")};
		static const TCHAR* const kTypes[] = {
			TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"), TEXT("UINT8"),
			TEXT("UINT16"), TEXT("UINT"), TEXT("UINT64"), TEXT("FLOAT32"), TEXT("FLOAT64")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(480);
		for (int32 Index = 0; Index < 480; ++Index)
		{
			const TCHAR* const Category = kCategories[Index / 120];
			const TCHAR* const Observation = kObservations[(Index / 40) % 3];
			const TCHAR* const Operator = kOperators[(Index / 10) % 4];
			const TCHAR* const Type = kTypes[Index % 10];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-INCREMENT-%s-%s-%s-%s"), Category, Observation, Operator, Type);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.TypeName = IndependentType(Type);
			Cell.OperatorNeedle = IndependentOperatorNeedle(Category, Operator);
			Cell.Expected = IndependentExpected(Observation, Operator);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpIncrementGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpIncrementGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpIncrementCategory;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpIncrementGenerator;
	using AngelscriptTest::Generate::FOpIncrementParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpIncrementGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-INCREMENT"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpIncrementLocalBeforePreIncrementInt"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpIncrementGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpIncrementGenerator dump path=%s cases=480 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (480));
	REQUIRE((Cases.Num()) == (480));
	CHECK((RepeatAggregate) == (Aggregate));

	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
	}

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (OwnedCase));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangOpIncrementLocalBeforePreIncrementInt()")));
	CHECK((CountOccurrences(Aggregate, TEXT("struct FIncrementFieldOwner_int\n{"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("int ApplyPreIncrementAlias_int(int& inout Value)"))) == (1));

	FOpIncrementParams DefaultParams;
	CHECK(Generator.BuildLegalSource(DefaultParams).Contains(TEXT("int Entry()")));
	FOpIncrementParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildLegalSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpIncrementGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		FString GeneratedBody;
		CHECK(HasExtractableEntry(Aggregate, Expected.EntryName));
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.TypeName + TEXT(" Input =")));
		CHECK(GeneratedBody.Contains(Expected.OperatorNeedle));
		if (HasExtractableEntry(Representative, Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FOpIncrementParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildLegalSource(InvalidName).IsEmpty());
	FOpIncrementParams InvalidEnum = DefaultParams;
	InvalidEnum.Category = static_cast<EOpIncrementCategory>(4);
	CHECK(Generator.BuildLegalSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-INCREMENT-"))) == (480));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpIncrementGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpIncrementGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

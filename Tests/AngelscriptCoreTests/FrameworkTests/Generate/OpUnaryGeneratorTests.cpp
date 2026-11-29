#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpUnaryGenerator.h"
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
		FString OperatorNeedle;
		FString OperandNeedle;
		int32 Expected = 0;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-OP-UNARY-MUTABLE_LVALUE-POSITIVE_INT-ZERO");

	static const TCHAR* OperationToken(const int32 Operation)
	{
		static const TCHAR* const kTokens[] = {
			TEXT("POSITIVE_INT8"), TEXT("POSITIVE_INT16"), TEXT("POSITIVE_INT"), TEXT("POSITIVE_INT64"),
			TEXT("POSITIVE_UINT8"), TEXT("POSITIVE_UINT16"), TEXT("POSITIVE_UINT"), TEXT("POSITIVE_UINT64"),
			TEXT("POSITIVE_FLOAT32"), TEXT("POSITIVE_FLOAT64"),
			TEXT("NEGATIVE_INT8"), TEXT("NEGATIVE_INT16"), TEXT("NEGATIVE_INT"), TEXT("NEGATIVE_INT64"),
			TEXT("NEGATIVE_UINT8"), TEXT("NEGATIVE_UINT16"), TEXT("NEGATIVE_UINT"), TEXT("NEGATIVE_UINT64"),
			TEXT("NEGATIVE_FLOAT32"), TEXT("NEGATIVE_FLOAT64"),
			TEXT("BIT_NOT_INT8"), TEXT("BIT_NOT_INT16"), TEXT("BIT_NOT_INT"), TEXT("BIT_NOT_INT64"),
			TEXT("BIT_NOT_UINT8"), TEXT("BIT_NOT_UINT16"), TEXT("BIT_NOT_UINT"), TEXT("BIT_NOT_UINT64")};
		return kTokens[Operation];
	}

	static const TCHAR* OperatorText(const int32 Operation)
	{
		if (Operation < 10)
		{
			return TEXT("+");
		}
		if (Operation < 20)
		{
			return TEXT("-");
		}
		return TEXT("~");
	}

	static int32 SourceType(const int32 Operation)
	{
		if (Operation < 10)
		{
			return Operation;
		}
		if (Operation < 20)
		{
			return Operation - 10;
		}
		return Operation - 20;
	}

	static int32 ResultType(const int32 Operation)
	{
		const int32 Source = SourceType(Operation);
		if (Operation >= 20 || Source <= 3 || Source >= 8)
		{
			return Source;
		}
		return Source - 4;
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kCategories[] = {
			TEXT("MUTABLE_LVALUE"), TEXT("CONST_LVALUE"), TEXT("TEMPORARY"), TEXT("FIELD"), TEXT("ALIAS")};
		static const TCHAR* const kValues[] = {
			TEXT("ZERO"), TEXT("ONE"), TEXT("NEGATIVE"), TEXT("NEAR_MIN"), TEXT("NEAR_MAX")};
		TArray<FExpectedCell> Cells;
		Cells.SetNum(700);
		for (int32 Index = 0; Index < 700; ++Index)
		{
			const int32 Category = Index / 140;
			const int32 Operation = (Index / 5) % 28;
			const int32 Value = Index % 5;
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-OP-UNARY-%s-%s-%s"),
				kCategories[Category],
				OperationToken(Operation),
				kValues[Value]);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Expected = 201 + ResultType(Operation);
			Cell.OperatorNeedle = OperatorText(Operation);
			if (Category == 0)
			{
				Cell.OperandNeedle = FString::Printf(TEXT("ObserveUnaryNumericType(%sValue)"), OperatorText(Operation));
			}
			else if (Category == 1)
			{
				Cell.OperandNeedle = TEXT("const ");
			}
			else if (Category == 2)
			{
				Cell.OperandNeedle = TEXT("MakeUnaryTemporary");
			}
			else if (Category == 3)
			{
				Cell.OperandNeedle = FString::Printf(TEXT("%sOwner.Value"), OperatorText(Operation));
			}
			else
			{
				Cell.OperandNeedle = TEXT("ObserveUnaryAliasType");
				Cell.OperatorNeedle = FString::Printf(TEXT("_%s(Value)"), OperationToken(Operation));
			}
		}
		return Cells;
	}

	static bool HasExtractableEntry(const FString& Source, const FString& EntryName)
	{
		const FString Header = FString::Printf(TEXT("int %s()"), *EntryName);
		return Source.StartsWith(Header) || Source.Contains(TEXT("\n") + Header);
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpUnaryGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpUnaryGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpUnaryCategory;
	using AngelscriptTest::Generate::EOpUnaryOperation;
	using AngelscriptTest::Generate::EOpUnaryValue;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpUnaryGenerator;
	using AngelscriptTest::Generate::FOpUnaryParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpUnaryGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-UNARY"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpUnaryMutableLvaluePositiveIntZero"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpUnaryGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpUnaryGenerator dump path=%s cases=700 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (700));
	REQUIRE((Cases.Num()) == (700));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpUnaryGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		CHECK(Cases[Index].bLimitedObservation);
		FString GeneratedBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.OperatorNeedle));
		CHECK(GeneratedBody.Contains(Expected.OperandNeedle));
		if (HasExtractableEntry(Representative, Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK((CountOccurrences(Aggregate, TEXT("int ObserveUnaryNumericType(int8 Value)"))) == (1));

	FOpUnaryParams DefaultParams;
	DefaultParams.Operation = EOpUnaryOperation::PositiveInt;
	CHECK(Generator.BuildUnarySource(DefaultParams).Contains(TEXT("int Entry()")));
	DefaultParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildUnarySource(DefaultParams).Contains(TEXT("int ProbeEntry()")));
	DefaultParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildUnarySource(DefaultParams).IsEmpty());
	FOpUnaryParams InvalidEnum;
	InvalidEnum.Category = static_cast<EOpUnaryCategory>(5);
	CHECK(Generator.BuildUnarySource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE")).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-UNARY-"))) == (700));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpUnaryGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpUnaryGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

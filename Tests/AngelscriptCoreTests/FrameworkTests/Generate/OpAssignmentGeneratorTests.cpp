#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpAssignmentGenerator.h"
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
		FString LiteralNeedle;
		FString CategoryNeedle;
		int32 Expected = 0;
		bool bLimited = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-OP-ASSIGNMENT-LOCAL-ASSIGN_INT");
	static constexpr const TCHAR* ZeroCaseId = TEXT("LANG-OP-ASSIGNMENT-LOCAL-MODULO_ASSIGN_INT");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentSupports(const TCHAR* Operation, const TCHAR* Type)
	{
		const bool bBool = FCString::Strcmp(Type, TEXT("BOOL")) == 0;
		const bool bFloat = FCString::Strcmp(Type, TEXT("FLOAT32")) == 0
			|| FCString::Strcmp(Type, TEXT("FLOAT64")) == 0;
		if (FCString::Strcmp(Operation, TEXT("ASSIGN")) == 0)
		{
			return true;
		}
		if (FCString::Strcmp(Operation, TEXT("ADD_ASSIGN")) == 0
			|| FCString::Strcmp(Operation, TEXT("SUBTRACT_ASSIGN")) == 0
			|| FCString::Strcmp(Operation, TEXT("MULTIPLY_ASSIGN")) == 0
			|| FCString::Strcmp(Operation, TEXT("DIVIDE_ASSIGN")) == 0
			|| FCString::Strcmp(Operation, TEXT("MODULO_ASSIGN")) == 0)
		{
			return !bBool;
		}
		if (FCString::Strcmp(Operation, TEXT("POWER_ASSIGN")) == 0)
		{
			return bFloat;
		}
		return !bBool && !bFloat;
	}

	static int32 IndependentExpected(const TCHAR* Operation, const TCHAR* Type)
	{
		if (FCString::Strcmp(Type, TEXT("BOOL")) == 0)
		{
			return 1;
		}
		if (FCString::Strcmp(Operation, TEXT("ASSIGN")) == 0
			|| FCString::Strcmp(Operation, TEXT("SUBTRACT_ASSIGN")) == 0
			|| FCString::Strcmp(Operation, TEXT("DIVIDE_ASSIGN")) == 0)
		{
			return 2;
		}
		if (FCString::Strcmp(Operation, TEXT("ADD_ASSIGN")) == 0
			|| FCString::Strcmp(Operation, TEXT("OR_ASSIGN")) == 0
			|| FCString::Strcmp(Operation, TEXT("XOR_ASSIGN")) == 0)
		{
			return 6;
		}
		if (FCString::Strcmp(Operation, TEXT("MULTIPLY_ASSIGN")) == 0)
		{
			return 8;
		}
		if (FCString::Strcmp(Operation, TEXT("MODULO_ASSIGN")) == 0
			|| FCString::Strcmp(Operation, TEXT("AND_ASSIGN")) == 0)
		{
			return 0;
		}
		if (FCString::Strcmp(Operation, TEXT("POWER_ASSIGN")) == 0
			|| FCString::Strcmp(Operation, TEXT("SHIFT_LEFT_ASSIGN")) == 0)
		{
			return 16;
		}
		return 1;
	}

	static FString IndependentOperatorNeedle(const TCHAR* Operation)
	{
		if (FCString::Strcmp(Operation, TEXT("ASSIGN")) == 0)
		{
			return TEXT("= Source");
		}
		if (FCString::Strcmp(Operation, TEXT("ADD_ASSIGN")) == 0)
		{
			return TEXT("+= Source");
		}
		if (FCString::Strcmp(Operation, TEXT("SUBTRACT_ASSIGN")) == 0)
		{
			return TEXT("-= Source");
		}
		if (FCString::Strcmp(Operation, TEXT("MULTIPLY_ASSIGN")) == 0)
		{
			return TEXT("*= Source");
		}
		if (FCString::Strcmp(Operation, TEXT("DIVIDE_ASSIGN")) == 0)
		{
			return TEXT("/= Source");
		}
		if (FCString::Strcmp(Operation, TEXT("MODULO_ASSIGN")) == 0)
		{
			return TEXT("%= Source");
		}
		if (FCString::Strcmp(Operation, TEXT("POWER_ASSIGN")) == 0)
		{
			return TEXT("**= Source");
		}
		if (FCString::Strcmp(Operation, TEXT("AND_ASSIGN")) == 0)
		{
			return TEXT("&= Source");
		}
		if (FCString::Strcmp(Operation, TEXT("OR_ASSIGN")) == 0)
		{
			return TEXT("|= Source");
		}
		if (FCString::Strcmp(Operation, TEXT("XOR_ASSIGN")) == 0)
		{
			return TEXT("^= Source");
		}
		if (FCString::Strcmp(Operation, TEXT("SHIFT_LEFT_ASSIGN")) == 0)
		{
			return TEXT("<<= Source");
		}
		if (FCString::Strcmp(Operation, TEXT("SHIFT_RIGHT_LOGICAL_ASSIGN")) == 0)
		{
			return TEXT(">>= Source");
		}
		return TEXT(">>>= Source");
	}

	static FString IndependentLiteralNeedle(const TCHAR* Type)
	{
		if (FCString::Strcmp(Type, TEXT("BOOL")) == 0)
		{
			return TEXT("bool Input = false;");
		}
		if (FCString::Strcmp(Type, TEXT("FLOAT32")) == 0)
		{
			return TEXT("float32 Input = 4.0f;");
		}
		if (FCString::Strcmp(Type, TEXT("FLOAT64")) == 0)
		{
			return TEXT("double Input = 4.0;");
		}
		if (FCString::Strcmp(Type, TEXT("INT8")) == 0)
		{
			return TEXT("int8 Input = 4;");
		}
		if (FCString::Strcmp(Type, TEXT("INT16")) == 0)
		{
			return TEXT("int16 Input = 4;");
		}
		if (FCString::Strcmp(Type, TEXT("INT64")) == 0)
		{
			return TEXT("int64 Input = 4;");
		}
		if (FCString::Strcmp(Type, TEXT("UINT8")) == 0)
		{
			return TEXT("uint8 Input = 4;");
		}
		if (FCString::Strcmp(Type, TEXT("UINT16")) == 0)
		{
			return TEXT("uint16 Input = 4;");
		}
		if (FCString::Strcmp(Type, TEXT("UINT")) == 0)
		{
			return TEXT("uint Input = 4;");
		}
		if (FCString::Strcmp(Type, TEXT("UINT64")) == 0)
		{
			return TEXT("uint64 Input = 4;");
		}
		return TEXT("int Input = 4;");
	}

	static FString IndependentAliasSuffix(const TCHAR* Operation)
	{
		if (FCString::Strcmp(Operation, TEXT("ASSIGN")) == 0)
		{
			return TEXT("Assign");
		}
		if (FCString::Strcmp(Operation, TEXT("ADD_ASSIGN")) == 0)
		{
			return TEXT("AddAssign");
		}
		if (FCString::Strcmp(Operation, TEXT("SUBTRACT_ASSIGN")) == 0)
		{
			return TEXT("SubtractAssign");
		}
		if (FCString::Strcmp(Operation, TEXT("MULTIPLY_ASSIGN")) == 0)
		{
			return TEXT("MultiplyAssign");
		}
		if (FCString::Strcmp(Operation, TEXT("DIVIDE_ASSIGN")) == 0)
		{
			return TEXT("DivideAssign");
		}
		if (FCString::Strcmp(Operation, TEXT("MODULO_ASSIGN")) == 0)
		{
			return TEXT("ModuloAssign");
		}
		if (FCString::Strcmp(Operation, TEXT("POWER_ASSIGN")) == 0)
		{
			return TEXT("PowerAssign");
		}
		if (FCString::Strcmp(Operation, TEXT("AND_ASSIGN")) == 0)
		{
			return TEXT("AndAssign");
		}
		if (FCString::Strcmp(Operation, TEXT("OR_ASSIGN")) == 0)
		{
			return TEXT("OrAssign");
		}
		if (FCString::Strcmp(Operation, TEXT("XOR_ASSIGN")) == 0)
		{
			return TEXT("XorAssign");
		}
		if (FCString::Strcmp(Operation, TEXT("SHIFT_LEFT_ASSIGN")) == 0)
		{
			return TEXT("ShiftLeftAssign");
		}
		if (FCString::Strcmp(Operation, TEXT("SHIFT_RIGHT_LOGICAL_ASSIGN")) == 0)
		{
			return TEXT("ShiftRightLogicalAssign");
		}
		return TEXT("ShiftRightArithmeticAssign");
	}

	static FString IndependentCategoryNeedle(const TCHAR* Category, const TCHAR* Operation, const TCHAR* Type)
	{
		if (FCString::Strcmp(Category, TEXT("FIELD")) == 0)
		{
			return TEXT("Owner.Value");
		}
		if (FCString::Strcmp(Category, TEXT("PROPERTY")) == 0)
		{
			return TEXT("MakeAssignmentProperty_");
		}
		if (FCString::Strcmp(Category, TEXT("ALIAS")) == 0)
		{
			return FString::Printf(TEXT("Apply%sAlias_"), *IndependentAliasSuffix(Operation));
		}
		(void)Type;
		return TEXT("Value = Input;");
	}

	static bool HasExtractableEntry(const FString& Source, const FString& EntryName)
	{
		const FString Header = FString::Printf(TEXT("int %s()"), *EntryName);
		return Source.StartsWith(Header) || Source.Contains(TEXT("\n") + Header);
	}

	static bool IndependentLimited(const TCHAR* Type)
	{
		return FCString::Strcmp(Type, TEXT("INT64")) == 0
			|| FCString::Strcmp(Type, TEXT("UINT64")) == 0
			|| FCString::Strcmp(Type, TEXT("FLOAT32")) == 0
			|| FCString::Strcmp(Type, TEXT("FLOAT64")) == 0;
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kCategories[] = {
			TEXT("LOCAL"), TEXT("FIELD"), TEXT("PROPERTY"), TEXT("ALIAS")};
		static const TCHAR* const kOperations[] = {
			TEXT("ASSIGN"),
			TEXT("ADD_ASSIGN"),
			TEXT("SUBTRACT_ASSIGN"),
			TEXT("MULTIPLY_ASSIGN"),
			TEXT("DIVIDE_ASSIGN"),
			TEXT("MODULO_ASSIGN"),
			TEXT("POWER_ASSIGN"),
			TEXT("AND_ASSIGN"),
			TEXT("OR_ASSIGN"),
			TEXT("XOR_ASSIGN"),
			TEXT("SHIFT_LEFT_ASSIGN"),
			TEXT("SHIFT_RIGHT_LOGICAL_ASSIGN"),
			TEXT("SHIFT_RIGHT_ARITHMETIC_ASSIGN")};
		static const TCHAR* const kTypes[] = {
			TEXT("INT8"),
			TEXT("INT16"),
			TEXT("INT"),
			TEXT("INT64"),
			TEXT("UINT8"),
			TEXT("UINT16"),
			TEXT("UINT"),
			TEXT("UINT64"),
			TEXT("FLOAT32"),
			TEXT("FLOAT64"),
			TEXT("BOOL")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(444);
		int32 Write = 0;
		for (int32 CategoryIndex = 0; CategoryIndex < 4; ++CategoryIndex)
		{
			for (int32 OperationIndex = 0; OperationIndex < 13; ++OperationIndex)
			{
				for (int32 TypeIndex = 0; TypeIndex < 11; ++TypeIndex)
				{
					const TCHAR* const Operation = kOperations[OperationIndex];
					const TCHAR* const Type = kTypes[TypeIndex];
					if (!IndependentSupports(Operation, Type))
					{
						continue;
					}
					const TCHAR* const Category = kCategories[CategoryIndex];
					FExpectedCell& Cell = Cells[Write];
					Cell.CaseId = FString::Printf(TEXT("LANG-OP-ASSIGNMENT-%s-%s_%s"), Category, Operation, Type);
					Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
					Cell.OperatorNeedle = IndependentOperatorNeedle(Operation);
					Cell.LiteralNeedle = IndependentLiteralNeedle(Type);
					Cell.CategoryNeedle = IndependentCategoryNeedle(Category, Operation, Type);
					Cell.Expected = IndependentExpected(Operation, Type);
					Cell.bLimited = IndependentLimited(Type);
					++Write;
				}
			}
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpAssignmentGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpAssignmentGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpAssignmentCategory;
	using AngelscriptTest::Generate::EOpAssignmentOperation;
	using AngelscriptTest::Generate::EOpAssignmentType;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpAssignmentGenerator;
	using AngelscriptTest::Generate::FOpAssignmentParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpAssignmentGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-ASSIGNMENT"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpAssignmentLocalAssignInt"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("OpAssignmentGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("OpAssignmentGenerator dump path=%s cases=444 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (444));
	REQUIRE((Cases.Num()) == (444));
	REQUIRE((ExpectedCells.Num()) == (444));

	int32 RejectCount = 0;
	int32 ZeroCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		CHECK(Cases[Index].ExpectedException.IsEmpty());
		CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("ObserveAssignment_")));
		CHECK((Cases[Index].bLimitedObservation) == (Expected.bLimited));
		if (Expected.Expected == 0)
		{
			++ZeroCount;
		}
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
	}
	CHECK((RejectCount) == (0));
	CHECK(ZeroCount > 0);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK((OwnedAgain) == (OwnedCase));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangOpAssignmentLocalAssignInt()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangOpAssignmentLocalAssignInt()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));
	CHECK((CountOccurrences(Aggregate, TEXT("struct FAssignmentFieldOwner_int\n{"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("int ApplyAssignAlias_int(int& inout Value, int Source)"))) == (1));

	FOpAssignmentParams DefaultParams;
	const FString DefaultSingle = Generator.BuildLegalSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FOpAssignmentParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildLegalSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpAssignmentGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.LiteralNeedle));
		CHECK(CaseSource.Contains(Expected.OperatorNeedle));
		CHECK(GeneratedBody.Contains(Expected.CategoryNeedle));
		if (Expected.CaseId.Contains(TEXT("BOOL")))
		{
			CHECK(GeneratedBody.Contains(TEXT("return Result ? 1 : 0;")));
		}
		else
		{
			CHECK(GeneratedBody.Contains(TEXT("return int(Result);")));
		}
		if (HasExtractableEntry(Representative, Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FOpAssignmentParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildLegalSource(InvalidName).IsEmpty());
	FOpAssignmentParams InvalidEnum = DefaultParams;
	InvalidEnum.Category = static_cast<EOpAssignmentCategory>(4);
	CHECK(Generator.BuildLegalSource(InvalidEnum).IsEmpty());
	FOpAssignmentParams RejectType = DefaultParams;
	RejectType.Operation = EOpAssignmentOperation::AddAssign;
	RejectType.Type = EOpAssignmentType::Bool;
	CHECK(Generator.BuildLegalSource(RejectType).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK((Generator.GetExpected(ZeroCaseId)) == (0));
	bool bFoundZeroCase = false;
	for (const FGeneratedCaseInfo& Info : Cases)
	{
		if (Info.CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Info.ExpectedReturn.IsSet());
			CHECK((Info.ExpectedReturn.Get(MIN_int32)) == (0));
		}
	}
	CHECK(bFoundZeroCase);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Expected));

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/OpAssignmentGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\OpAssignmentGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-ASSIGNMENT-"))) == (444));
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		CHECK(Dump.Contains(FString::Printf(TEXT("// Case: %s"), *Expected.CaseId)));
		FString DumpBody;
		CHECK(ExtractFunction(Dump, Expected.EntryName, DumpBody));
		FString AggregateBody;
		CHECK(ExtractFunction(Aggregate, Expected.EntryName, AggregateBody));
		CHECK((DumpBody) == (AggregateBody));
	}
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/OpAssignmentGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpAssignmentGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

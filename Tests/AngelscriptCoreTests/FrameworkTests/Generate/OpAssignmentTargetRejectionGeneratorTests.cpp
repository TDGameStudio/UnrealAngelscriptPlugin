#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestOpAssignmentTargetRejectionGenerator.h"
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
		FString TargetNeedle;
		FString LiteralNeedle;
	};

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-OP-ASSIGNMENT-TARGET-REJECTION-CONST_INVALID-ASSIGN_INT");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-OP-ASSIGNMENT-LOCAL-ASSIGN_INT");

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

	static FString IndependentOperatorNeedle(const TCHAR* Operation)
	{
		if (FCString::Strcmp(Operation, TEXT("ASSIGN")) == 0)
		{
			return TEXT("= Source; // ASSIGNMENT_CAUSE");
		}
		if (FCString::Strcmp(Operation, TEXT("ADD_ASSIGN")) == 0)
		{
			return TEXT("+= Source; // ASSIGNMENT_CAUSE");
		}
		if (FCString::Strcmp(Operation, TEXT("SUBTRACT_ASSIGN")) == 0)
		{
			return TEXT("-= Source; // ASSIGNMENT_CAUSE");
		}
		if (FCString::Strcmp(Operation, TEXT("MULTIPLY_ASSIGN")) == 0)
		{
			return TEXT("*= Source; // ASSIGNMENT_CAUSE");
		}
		if (FCString::Strcmp(Operation, TEXT("DIVIDE_ASSIGN")) == 0)
		{
			return TEXT("/= Source; // ASSIGNMENT_CAUSE");
		}
		if (FCString::Strcmp(Operation, TEXT("MODULO_ASSIGN")) == 0)
		{
			return TEXT("%= Source; // ASSIGNMENT_CAUSE");
		}
		if (FCString::Strcmp(Operation, TEXT("POWER_ASSIGN")) == 0)
		{
			return TEXT("**= Source; // ASSIGNMENT_CAUSE");
		}
		if (FCString::Strcmp(Operation, TEXT("AND_ASSIGN")) == 0)
		{
			return TEXT("&= Source; // ASSIGNMENT_CAUSE");
		}
		if (FCString::Strcmp(Operation, TEXT("OR_ASSIGN")) == 0)
		{
			return TEXT("|= Source; // ASSIGNMENT_CAUSE");
		}
		if (FCString::Strcmp(Operation, TEXT("XOR_ASSIGN")) == 0)
		{
			return TEXT("^= Source; // ASSIGNMENT_CAUSE");
		}
		if (FCString::Strcmp(Operation, TEXT("SHIFT_LEFT_ASSIGN")) == 0)
		{
			return TEXT("<<= Source; // ASSIGNMENT_CAUSE");
		}
		if (FCString::Strcmp(Operation, TEXT("SHIFT_RIGHT_LOGICAL_ASSIGN")) == 0)
		{
			return TEXT(">>= Source; // ASSIGNMENT_CAUSE");
		}
		return TEXT(">>>= Source; // ASSIGNMENT_CAUSE");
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
		return FString::Printf(TEXT("int Input = 4;"));
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kTargets[] = {TEXT("CONST_INVALID"), TEXT("TEMPORARY_INVALID")};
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
		Cells.SetNum(222);
		int32 Write = 0;
		for (int32 TargetIndex = 0; TargetIndex < 2; ++TargetIndex)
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
					const TCHAR* const Target = kTargets[TargetIndex];
					FExpectedCell& Cell = Cells[Write];
					Cell.CaseId = FString::Printf(
						TEXT("LANG-OP-ASSIGNMENT-TARGET-REJECTION-%s-%s_%s"), Target, Operation, Type);
					Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
					Cell.OperatorNeedle = IndependentOperatorNeedle(Operation);
					Cell.TargetNeedle = FCString::Strcmp(Target, TEXT("CONST_INVALID")) == 0
						? TEXT("const ")
						: TEXT("MakeRejectedAssignmentTemporary(Input)");
					if (FCString::Strcmp(Type, TEXT("INT")) == 0)
					{
						Cell.LiteralNeedle = TEXT("int Input = 4;");
					}
					else if (FCString::Strcmp(Type, TEXT("INT8")) == 0)
					{
						Cell.LiteralNeedle = TEXT("int8 Input = 4;");
					}
					else if (FCString::Strcmp(Type, TEXT("INT16")) == 0)
					{
						Cell.LiteralNeedle = TEXT("int16 Input = 4;");
					}
					else if (FCString::Strcmp(Type, TEXT("INT64")) == 0)
					{
						Cell.LiteralNeedle = TEXT("int64 Input = 4;");
					}
					else if (FCString::Strcmp(Type, TEXT("UINT8")) == 0)
					{
						Cell.LiteralNeedle = TEXT("uint8 Input = 4;");
					}
					else if (FCString::Strcmp(Type, TEXT("UINT16")) == 0)
					{
						Cell.LiteralNeedle = TEXT("uint16 Input = 4;");
					}
					else if (FCString::Strcmp(Type, TEXT("UINT")) == 0)
					{
						Cell.LiteralNeedle = TEXT("uint Input = 4;");
					}
					else if (FCString::Strcmp(Type, TEXT("UINT64")) == 0)
					{
						Cell.LiteralNeedle = TEXT("uint64 Input = 4;");
					}
					else
					{
						Cell.LiteralNeedle = IndependentLiteralNeedle(Type);
					}
					++Write;
				}
			}
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.OpAssignmentTargetRejectionGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][OpAssignmentTargetRejectionGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EOpAssignmentTargetRejectionOperation;
	using AngelscriptTest::Generate::EOpAssignmentTargetRejectionTarget;
	using AngelscriptTest::Generate::EOpAssignmentTargetRejectionType;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FOpAssignmentTargetRejectionGenerator;
	using AngelscriptTest::Generate::FOpAssignmentTargetRejectionParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FOpAssignmentTargetRejectionGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-OP-ASSIGNMENT-TARGET-REJECTION"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangOpAssignmentTargetRejectionConstInvalidAssignInt"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile = AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(
		TEXT("OpAssignmentTargetRejectionGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(
		LogTemp,
		Display,
		TEXT("OpAssignmentTargetRejectionGenerator dump path=%s cases=222 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (0));
	REQUIRE((Cases.Num()) == (222));
	REQUIRE((ExpectedCells.Num()) == (222));
	REQUIRE((RejectIds.Num()) == (222));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.IsEmpty());

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/OpAssignmentTargetRejectionGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString()));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
		CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
		CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
		CHECK(Cases[Index].ExpectedException.IsEmpty());
		CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
		CHECK(RejectIds.Contains(Expected.CaseId));
		const FString RejectSource = Generator.BuildRejectSource(Expected.CaseId);
		CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
		CHECK(RejectSource.Contains(Expected.OperatorNeedle));
		CHECK(RejectSource.Contains(Expected.TargetNeedle));
		CHECK(RejectSource.Contains(Expected.LiteralNeedle));
		FString GeneratedBody;
		CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
		++RejectCount;
	}
	CHECK((RejectCount) == (222));

	const FString OwnedReject = Generator.BuildRejectSource(ProbeCaseId);
	CHECK((Generator.BuildRejectSource(ProbeCaseId)) == (OwnedReject));
	CHECK(OwnedReject.Contains(TEXT("int EntryLangOpAssignmentTargetRejectionConstInvalidAssignInt()")));

	FOpAssignmentTargetRejectionParams DefaultParams;
	const FString DefaultSingle = Generator.BuildTargetRejectionSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));
	FOpAssignmentTargetRejectionParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildTargetRejectionSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildTargetRejectionSource(ProbeParams).Contains(TEXT("int Entry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildTargetRejectionSource(ProbeParams).IsEmpty());
	FOpAssignmentTargetRejectionParams InvalidEnum = DefaultParams;
	InvalidEnum.Target = static_cast<EOpAssignmentTargetRejectionTarget>(2);
	CHECK(Generator.BuildTargetRejectionSource(InvalidEnum).IsEmpty());
	FOpAssignmentTargetRejectionParams Unsupported = DefaultParams;
	Unsupported.Operation = EOpAssignmentTargetRejectionOperation::AddAssign;
	Unsupported.Type = EOpAssignmentTargetRejectionType::Bool;
	CHECK(Generator.BuildTargetRejectionSource(Unsupported).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK(Generator.BuildRejectSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK((Generator.GetExpected(ProbeCaseId)) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK_FALSE(Relisted[0].ExpectedReturn.IsSet());

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-OP-ASSIGNMENT-TARGET-REJECTION-"))) == (222));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (222));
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
		TEXT("C:/no-such-root/OpAssignmentTargetRejectionGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("OpAssignmentTargetRejectionGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

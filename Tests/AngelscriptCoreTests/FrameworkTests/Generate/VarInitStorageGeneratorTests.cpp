#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestVarInitStorageGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-VAR-INIT-STORAGE-DEFAULT-LOCAL-INT8");
	static constexpr const TCHAR* ZeroCaseId = TEXT("LANG-VAR-INIT-STORAGE-DEFAULT-LOCAL-INT8");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentReject(const TCHAR* Initializer, const TCHAR* Storage, const TCHAR* Type)
	{
		if (FCString::Strcmp(Initializer, TEXT("DEFAULT")) == 0 && FCString::Strcmp(Storage, TEXT("AUTO")) == 0)
		{
			return true;
		}
		return FCString::Strcmp(Storage, TEXT("CONST_GLOBAL")) == 0
			&& FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Initializer, const TCHAR* Type)
	{
		if (FCString::Strcmp(Initializer, TEXT("DEFAULT")) == 0)
		{
			return 0;
		}
		const bool bObject = FCString::Strcmp(Type, TEXT("SCRIPT_VALUE")) == 0
			|| FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0;
		if (FCString::Strcmp(Initializer, TEXT("EXPRESSION")) == 0
			&& FCString::Strcmp(Type, TEXT("BOOL")) != 0
			&& FCString::Strcmp(Type, TEXT("ENUM")) != 0
			&& !bObject)
		{
			return 2;
		}
		return 1;
	}

	static FString IndependentNeedle(const TCHAR* Initializer, const TCHAR* Storage, const TCHAR* Type)
	{
		if (IndependentReject(Initializer, Storage, Type)
			&& FCString::Strcmp(Storage, TEXT("AUTO")) == 0)
		{
			return TEXT("auto VariableValue;");
		}
		if (IndependentReject(Initializer, Storage, Type))
		{
			return TEXT("NativeValue.Value");
		}
		if (FCString::Strcmp(Storage, TEXT("CONST_GLOBAL")) == 0)
		{
			return TEXT("VariableValue");
		}
		if (FCString::Strcmp(Storage, TEXT("FIELD_LINKAGE")) == 0)
		{
			return TEXT("FVariableHolder");
		}
		if (FCString::Strcmp(Storage, TEXT("LOOP_INITIALIZER")) == 0)
		{
			return TEXT("for (");
		}
		if (FCString::Strcmp(Storage, TEXT("BRANCH_LOCAL")) == 0)
		{
			return TEXT("if (true)");
		}
		if (FCString::Strcmp(Storage, TEXT("AUTO")) == 0)
		{
			return TEXT("auto VariableValue =");
		}
		if (FCString::Strcmp(Initializer, TEXT("DEFAULT")) == 0)
		{
			return TEXT("VariableValue;");
		}
		if (FCString::Strcmp(Initializer, TEXT("EXPRESSION")) == 0
			&& FCString::Strcmp(Type, TEXT("INT")) == 0)
		{
			return TEXT("1 + 1");
		}
		if (FCString::Strcmp(Initializer, TEXT("COPY")) == 0)
		{
			return TEXT("VariableSource");
		}
		if (FCString::Strcmp(Initializer, TEXT("FUNCTION_RETURN")) == 0)
		{
			return TEXT("MakeVariableValue");
		}
		if (FCString::Strcmp(Initializer, TEXT("CONDITIONAL")) == 0)
		{
			return TEXT("true ?");
		}
		if (FCString::Strcmp(Initializer, TEXT("LITERAL")) == 0 && FCString::Strcmp(Type, TEXT("INT8")) == 0)
		{
			return TEXT("int8 VariableValue = 1;");
		}
		return TEXT("VariableValue");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kInitializers[] = {
			TEXT("DEFAULT"), TEXT("LITERAL"), TEXT("EXPRESSION"), TEXT("COPY"),
			TEXT("CONSTRUCTOR"), TEXT("FUNCTION_RETURN"), TEXT("CONDITIONAL")};
		static const TCHAR* const kStorages[] = {
			TEXT("LOCAL"), TEXT("CONST_LOCAL"), TEXT("AUTO"), TEXT("LOOP_INITIALIZER"),
			TEXT("BRANCH_LOCAL"), TEXT("CONST_GLOBAL"), TEXT("FIELD_LINKAGE")};
		static const TCHAR* const kTypes[] = {
			TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"), TEXT("UINT8"), TEXT("UINT16"),
			TEXT("UINT"), TEXT("UINT64"), TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("BOOL"), TEXT("ENUM"),
			TEXT("TYPEDEF"), TEXT("SCRIPT_VALUE"), TEXT("NATIVE_VALUE")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(735);
		for (int32 Index = 0; Index < 735; ++Index)
		{
			const TCHAR* const Initializer = kInitializers[Index / 105];
			const TCHAR* const Storage = kStorages[(Index / 15) % 7];
			const TCHAR* const Type = kTypes[Index % 15];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-VAR-INIT-STORAGE-%s-%s-%s"), Initializer, Storage, Type);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Initializer, Storage, Type);
			Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Initializer, Type);
			Cell.Needle = IndependentNeedle(Initializer, Storage, Type);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.VarInitStorageGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][VarInitStorageGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EVarInitKind;
	using AngelscriptTest::Generate::EVarInitStorage;
	using AngelscriptTest::Generate::EVarInitType;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FVarInitStorageGenerator;
	using AngelscriptTest::Generate::FVarInitStorageParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FVarInitStorageGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-VAR-INIT-STORAGE"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangVarInitStorageDefaultLocalInt8"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("VarInitStorageGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(
		LogTemp,
		Display,
		TEXT("VarInitStorageGenerator dump path=%s cases=735 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (713));
	REQUIRE((Cases.Num()) == (735));
	REQUIRE((RejectIds.Num()) == (22));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/VarInitStorageGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 ZeroCount = 0;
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
			CHECK((Generator.BuildCaseSource(Expected.CaseId)) == (RejectSource));
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
			{
				FString GoldBody;
				CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
				CHECK((GeneratedBody) == (GoldBody));
			}
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			if (Expected.Expected == 0)
			{
				++ZeroCount;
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
	}
	CHECK((RejectCount) == (22));
	CHECK(ZeroCount > 0);
	CHECK((CountOccurrences(Aggregate, TEXT("enum ENativeCaseEnum\n"))) == (1));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (OwnedCase));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangVarInitStorageDefaultLocalInt8()")));

	FVarInitStorageParams DefaultParams;
	CHECK(Generator.BuildVariableSource(DefaultParams).Contains(TEXT("int Entry()")));
	FVarInitStorageParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildVariableSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildVariableSource(ProbeParams).IsEmpty());
	FVarInitStorageParams InvalidEnum = DefaultParams;
	InvalidEnum.Initializer = static_cast<EVarInitKind>(7);
	CHECK(Generator.BuildVariableSource(InvalidEnum).IsEmpty());
	FVarInitStorageParams RejectParams = DefaultParams;
	RejectParams.Storage = EVarInitStorage::Auto;
	CHECK(Generator.BuildVariableSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK((Generator.GetExpected(ZeroCaseId)) == (0));
	bool bFoundZeroCase = false;
	for (int32 Index = 0; Index < Cases.Num(); ++Index)
	{
		if (Cases[Index].CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (0));
		}
	}
	CHECK(bFoundZeroCase);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (0));

	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-VAR-INIT-STORAGE-"))) == (735));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (22));
	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/VarInitStorageGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\VarInitStorageGenerator.as"))));
	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/VarInitStorageGenerator.as"),
		Dump,
		ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("VarInitStorageGenerator.as")),
		Dump,
		FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

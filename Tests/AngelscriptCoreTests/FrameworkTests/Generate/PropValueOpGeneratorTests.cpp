#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestPropValueOpGenerator.h"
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
		FString TypeNeedle;
		int32 Expected = 0;
		bool bReject = false;
		bool bHost = false;
		bool bLimited = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-PROP-VALUE-OP-DEFAULT_READ-MUTABLE-INT8");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentBoolOrEnum(const TCHAR* Type)
	{
		return FCString::Strcmp(Type, TEXT("BOOL")) == 0 || FCString::Strcmp(Type, TEXT("ENUM")) == 0;
	}

	static bool IndependentSupportsCompound(const TCHAR* Type)
	{
		return !IndependentBoolOrEnum(Type)
			&& FCString::Strcmp(Type, TEXT("SCRIPT_VALUE")) != 0
			&& FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) != 0;
	}

	static bool IndependentReject(const TCHAR* Operation, const TCHAR* Receiver, const TCHAR* Type)
	{
		if (FCString::Strcmp(Receiver, TEXT("CONST")) == 0
			&& FCString::Strcmp(Operation, TEXT("DEFAULT_READ")) != 0
			&& FCString::Strcmp(Operation, TEXT("COPY")) != 0)
		{
			return true;
		}
		return FCString::Strcmp(Operation, TEXT("COMPOUND_WRITE")) == 0 && !IndependentSupportsCompound(Type);
	}

	static int32 IndependentCore(const TCHAR* Type, const TCHAR* Operation)
	{
		if (FCString::Strcmp(Operation, TEXT("DEFAULT_READ")) == 0)
		{
			return 0;
		}
		if (FCString::Strcmp(Operation, TEXT("COPY")) == 0)
		{
			return IndependentBoolOrEnum(Type) ? 1 : 37;
		}
		return IndependentBoolOrEnum(Type) ? 1 : 29;
	}

	static int32 IndependentMarker(const TCHAR* Receiver)
	{
		return (FCString::Strcmp(Receiver, TEXT("BASE_VIEW")) == 0
			|| FCString::Strcmp(Receiver, TEXT("DERIVED_VIEW")) == 0)
			? 22
			: 11;
	}

	static FString IndependentNeedle(const TCHAR* Operation)
	{
		if (FCString::Strcmp(Operation, TEXT("WRITE")) == 0)
		{
			return TEXT("Receiver.Stored = ");
		}
		if (FCString::Strcmp(Operation, TEXT("COMPOUND_WRITE")) == 0)
		{
			return TEXT("Receiver.Stored += ");
		}
		if (FCString::Strcmp(Operation, TEXT("COPY")) == 0)
		{
			return TEXT("CopyValue = Receiver.Stored;");
		}
		if (FCString::Strcmp(Operation, TEXT("REFERENCE_MUTATION")) == 0)
		{
			return TEXT("MutateStoredProperty_");
		}
		return TEXT("int CoreResult = ObserveStoredProperty_");
	}

	static FString IndependentScriptType(const TCHAR* Type)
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
			return TEXT("float");
		}
		if (FCString::Strcmp(Type, TEXT("FLOAT64")) == 0)
		{
			return TEXT("double");
		}
		if (FCString::Strcmp(Type, TEXT("BOOL")) == 0)
		{
			return TEXT("bool");
		}
		if (FCString::Strcmp(Type, TEXT("ENUM")) == 0)
		{
			return TEXT("ENativeCaseEnum");
		}
		if (FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0)
		{
			return TEXT("NativeCaseAlias");
		}
		if (FCString::Strcmp(Type, TEXT("SCRIPT_VALUE")) == 0)
		{
			return TEXT("FScriptCaseValue");
		}
		if (FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0)
		{
			return TEXT("FNativeCaseValue");
		}
		return TEXT("int");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kOps[] = {
			TEXT("DEFAULT_READ"), TEXT("WRITE"), TEXT("COMPOUND_WRITE"), TEXT("COPY"), TEXT("REFERENCE_MUTATION")};
		static const TCHAR* const kReceivers[] = {
			TEXT("MUTABLE"), TEXT("CONST"), TEXT("BASE_VIEW"), TEXT("DERIVED_VIEW")};
		static const TCHAR* const kTypes[] = {
			TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"), TEXT("UINT8"), TEXT("UINT16"),
			TEXT("UINT"), TEXT("UINT64"), TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("BOOL"), TEXT("ENUM"),
			TEXT("TYPEDEF"), TEXT("SCRIPT_VALUE"), TEXT("NATIVE_VALUE")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(300);
		for (int32 Index = 0; Index < 300; ++Index)
		{
			const TCHAR* const Operation = kOps[Index / 60];
			const TCHAR* const Receiver = kReceivers[(Index / 15) % 4];
			const TCHAR* const Type = kTypes[Index % 15];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-PROP-VALUE-OP-%s-%s-%s"), Operation, Receiver, Type);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Operation, Receiver, Type);
			Cell.Expected = Cell.bReject
				? 0
				: IndependentCore(Type, Operation) * 100 + IndependentMarker(Receiver);
			Cell.Needle = IndependentNeedle(Operation);
			Cell.TypeNeedle = FString::Printf(
				TEXT("ObserveStoredProperty_%s(%s Value)"),
				*Cell.EntryName,
				*IndependentScriptType(Type));
			Cell.bHost = FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0
				|| FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0;
			Cell.bLimited = Cell.bHost
				|| FCString::Strcmp(Type, TEXT("FLOAT32")) == 0
				|| FCString::Strcmp(Type, TEXT("FLOAT64")) == 0
				|| FCString::Strcmp(Type, TEXT("INT64")) == 0
				|| FCString::Strcmp(Type, TEXT("UINT64")) == 0;
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.PropValueOpGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][PropValueOpGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EPropValueOpOperation;
	using AngelscriptTest::Generate::EPropValueOpReceiver;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FPropValueOpGenerator;
	using AngelscriptTest::Generate::FPropValueOpParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FPropValueOpGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-PROP-VALUE-OP"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangPropValueOpDefaultReadMutableInt8"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("PropValueOpGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("PropValueOpGenerator dump path=%s cases=300 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (243));
	REQUIRE((Cases.Num()) == (300));
	REQUIRE((RejectIds.Num()) == (57));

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
			CHECK(RejectSource.Contains(Expected.TypeNeedle));
			FString RejectBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, RejectBody));
			CHECK(RejectBody.Contains(Expected.Needle));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Cases[Index].Execution == (Expected.bHost
				? EGeneratedCaseExecution::RequiresHostSetup
				: EGeneratedCaseExecution::Standalone));
			CHECK((Cases[Index].bLimitedObservation) == (Expected.bLimited));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
	}
	CHECK((RejectCount) == (57));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangPropValueOpDefaultReadMutableInt8()")));
	CHECK((CountOccurrences(Aggregate, TEXT("enum ENativeCaseEnum\n"))) == (1));

	FPropValueOpParams DefaultParams;
	CHECK(Generator.BuildStoredPropertySource(DefaultParams).Contains(TEXT("int Entry()")));
	FPropValueOpParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildStoredPropertySource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/PropValueOpGenerator/RepresentativeSources.as"));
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
		CHECK(GeneratedBody.Contains(TEXT("return CoreResult * 100 + Receiver.ReceiverMarker;")));
		CHECK(Aggregate.Contains(Expected.TypeNeedle));
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FPropValueOpParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildStoredPropertySource(InvalidName).IsEmpty());
	FPropValueOpParams InvalidEnum = DefaultParams;
	InvalidEnum.Operation = static_cast<EPropValueOpOperation>(5);
	CHECK(Generator.BuildStoredPropertySource(InvalidEnum).IsEmpty());
	FPropValueOpParams RejectParams = DefaultParams;
	RejectParams.Operation = EPropValueOpOperation::Write;
	RejectParams.Receiver = EPropValueOpReceiver::Const;
	CHECK(Generator.BuildStoredPropertySource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Expected));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-PROP-VALUE-OP-"))) == (300));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (57));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/PropValueOpGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("PropValueOpGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

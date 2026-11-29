#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestPropIndexedGenerator.h"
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
		int32 Marker = 0;
		bool bReject = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-PROP-INDEXED-SAME_TYPE-INT8-READ-MUTABLE");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentFirstMatches(const TCHAR* Candidate, const TCHAR* IndexType)
	{
		if (FCString::Strcmp(Candidate, TEXT("UNRELATED")) == 0)
		{
			return false;
		}
		if (FCString::Strcmp(Candidate, TEXT("SAME_TYPE")) == 0
			|| FCString::Strcmp(Candidate, TEXT("COMPETING_PRIMARY_FIRST")) == 0)
		{
			return true;
		}
		return FCString::Strcmp(IndexType, TEXT("BOOL")) != 0 && FCString::Strcmp(IndexType, TEXT("ENUM")) != 0;
	}

	static bool IndependentCompeting(const TCHAR* Candidate)
	{
		return FCString::Strcmp(Candidate, TEXT("COMPETING_PRIMARY_FIRST")) == 0
			|| FCString::Strcmp(Candidate, TEXT("COMPETING_SECONDARY_FIRST")) == 0;
	}

	static bool IndependentReject(const TCHAR* Candidate, const TCHAR* IndexType, const TCHAR* Operation, const TCHAR* Receiver)
	{
		if (FCString::Strcmp(Operation, TEXT("COMPOUND")) == 0)
		{
			return true;
		}
		if (FCString::Strcmp(Operation, TEXT("READ")) == 0 && IndependentCompeting(Candidate))
		{
			return true;
		}
		if (!IndependentFirstMatches(Candidate, IndexType))
		{
			return true;
		}
		return FCString::Strcmp(Operation, TEXT("WRITE")) == 0 && FCString::Strcmp(Receiver, TEXT("CONST")) == 0;
	}

	static int32 IndependentMarker(const TCHAR* Candidate)
	{
		if (FCString::Strcmp(Candidate, TEXT("SAME_TYPE")) == 0)
		{
			return 101;
		}
		if (FCString::Strcmp(Candidate, TEXT("ADJACENT_NUMERIC")) == 0)
		{
			return 201;
		}
		if (FCString::Strcmp(Candidate, TEXT("CROSS_FAMILY")) == 0)
		{
			return 301;
		}
		if (FCString::Strcmp(Candidate, TEXT("COMPETING_PRIMARY_FIRST")) == 0)
		{
			return 401;
		}
		if (FCString::Strcmp(Candidate, TEXT("COMPETING_SECONDARY_FIRST")) == 0)
		{
			return 402;
		}
		return 0;
	}

	static int32 IndependentArgument(const TCHAR* IndexType)
	{
		return FCString::Strcmp(IndexType, TEXT("BOOL")) == 0 ? 1 : 3;
	}

	static int32 IndependentExpected(const TCHAR* Candidate, const TCHAR* IndexType, const TCHAR* Operation)
	{
		const int32 Marker = IndependentMarker(Candidate);
		const int32 Argument = IndependentArgument(IndexType);
		return FCString::Strcmp(Operation, TEXT("READ")) == 0
			? Marker * 100 + Argument
			: Marker * 10000 + Argument * 100 + 73;
	}

	static FString IndependentTypeNeedle(const TCHAR* IndexType)
	{
		if (FCString::Strcmp(IndexType, TEXT("INT8")) == 0)
		{
			return TEXT("\tint8 Index = 3;");
		}
		if (FCString::Strcmp(IndexType, TEXT("INT16")) == 0)
		{
			return TEXT("\tint16 Index = 3;");
		}
		if (FCString::Strcmp(IndexType, TEXT("INT64")) == 0)
		{
			return TEXT("\tint64 Index = 3;");
		}
		if (FCString::Strcmp(IndexType, TEXT("UINT8")) == 0)
		{
			return TEXT("\tuint8 Index = 3;");
		}
		if (FCString::Strcmp(IndexType, TEXT("UINT16")) == 0)
		{
			return TEXT("\tuint16 Index = 3;");
		}
		if (FCString::Strcmp(IndexType, TEXT("UINT")) == 0)
		{
			return TEXT("\tuint Index = 3;");
		}
		if (FCString::Strcmp(IndexType, TEXT("UINT64")) == 0)
		{
			return TEXT("\tuint64 Index = 3;");
		}
		if (FCString::Strcmp(IndexType, TEXT("FLOAT32")) == 0)
		{
			return TEXT("\tfloat Index = 3.0f;");
		}
		if (FCString::Strcmp(IndexType, TEXT("FLOAT64")) == 0)
		{
			return TEXT("\tdouble Index = 3.0;");
		}
		if (FCString::Strcmp(IndexType, TEXT("BOOL")) == 0)
		{
			return TEXT("\tbool Index = true;");
		}
		if (FCString::Strcmp(IndexType, TEXT("ENUM")) == 0)
		{
			return TEXT("\tERegisteredIndex Index = ERegisteredIndex::Three;");
		}
		if (FCString::Strcmp(IndexType, TEXT("TYPEDEF")) == 0)
		{
			return TEXT("\tRegisteredIndexAlias Index = 3;");
		}
		return TEXT("\tint Index = 3;");
	}

	static FString IndependentNeedle(const TCHAR* Operation)
	{
		if (FCString::Strcmp(Operation, TEXT("READ")) == 0)
		{
			return TEXT("return Receiver.Value[Index];");
		}
		if (FCString::Strcmp(Operation, TEXT("WRITE")) == 0)
		{
			return TEXT("Receiver.Value[Index] = 73;");
		}
		return TEXT("Receiver.Value[Index] += 5;");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kCandidates[] = {
			TEXT("SAME_TYPE"), TEXT("ADJACENT_NUMERIC"), TEXT("CROSS_FAMILY"),
			TEXT("COMPETING_PRIMARY_FIRST"), TEXT("COMPETING_SECONDARY_FIRST"), TEXT("UNRELATED")};
		static const TCHAR* const kTypes[] = {
			TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"), TEXT("UINT8"), TEXT("UINT16"),
			TEXT("UINT"), TEXT("UINT64"), TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("BOOL"), TEXT("ENUM"),
			TEXT("TYPEDEF")};
		static const TCHAR* const kOps[] = {TEXT("READ"), TEXT("WRITE"), TEXT("COMPOUND")};
		static const TCHAR* const kReceivers[] = {TEXT("MUTABLE"), TEXT("CONST")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(468);
		for (int32 Index = 0; Index < 468; ++Index)
		{
			const TCHAR* const Candidate = kCandidates[Index / 78];
			const TCHAR* const Type = kTypes[(Index / 6) % 13];
			const TCHAR* const Operation = kOps[(Index / 2) % 3];
			const TCHAR* const Receiver = kReceivers[Index % 2];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-PROP-INDEXED-%s-%s-%s-%s"), Candidate, Type, Operation, Receiver);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Candidate, Type, Operation, Receiver);
			Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Candidate, Type, Operation);
			Cell.Marker = IndependentMarker(Candidate);
			Cell.Needle = IndependentNeedle(Operation);
			Cell.TypeNeedle = IndependentTypeNeedle(Type);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.PropIndexedGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][PropIndexedGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EPropIndexedCandidateSet;
	using AngelscriptTest::Generate::EPropIndexedOperation;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FPropIndexedGenerator;
	using AngelscriptTest::Generate::FPropIndexedParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FPropIndexedGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-PROP-INDEXED"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangPropIndexedSameTypeInt8ReadMutable"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("PropIndexedGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("PropIndexedGenerator dump path=%s cases=468 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (129));
	REQUIRE((Cases.Num()) == (468));
	REQUIRE((RejectIds.Num()) == (339));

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
			CHECK(RejectBody.Contains(Expected.Needle));
			CHECK(RejectBody.Contains(Expected.TypeNeedle));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
	}
	CHECK((RejectCount) == (339));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangPropIndexedSameTypeInt8ReadMutable()")));
	CHECK((CountOccurrences(Aggregate, TEXT("enum ERegisteredIndex\n"))) == (1));

	FPropIndexedParams DefaultParams;
	CHECK(Generator.BuildIndexedPropertySource(DefaultParams).Contains(TEXT("int Entry()")));
	FPropIndexedParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildIndexedPropertySource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/PropIndexedGenerator/RepresentativeSources.as"));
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
		CHECK(GeneratedBody.Contains(Expected.TypeNeedle));
		CHECK(GeneratedBody.Contains(
			FString::Printf(TEXT("const int CandidateMarker = %d;"), Expected.Marker)));
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FPropIndexedParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildIndexedPropertySource(InvalidName).IsEmpty());
	FPropIndexedParams InvalidEnum = DefaultParams;
	InvalidEnum.CandidateSet = static_cast<EPropIndexedCandidateSet>(6);
	CHECK(Generator.BuildIndexedPropertySource(InvalidEnum).IsEmpty());
	FPropIndexedParams RejectParams = DefaultParams;
	RejectParams.Operation = EPropIndexedOperation::Compound;
	CHECK(Generator.BuildIndexedPropertySource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-PROP-INDEXED-"))) == (468));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (339));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/PropIndexedGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("PropIndexedGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

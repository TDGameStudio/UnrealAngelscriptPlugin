#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestRefSourceOpGenerator.h"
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
		bool bFault = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-REF-SOURCE-OP-INITIALIZE-MUTABLE-NEW_LOCAL");

	static bool IndependentReject(const TCHAR* Operation, const TCHAR* Qualifier)
	{
		if (FCString::Strcmp(Qualifier, TEXT("CONST_REMOVAL_INVALID")) == 0)
		{
			return true;
		}
		return FCString::Strcmp(Operation, TEXT("ALIAS_MUTATION")) == 0
			&& FCString::Strcmp(Qualifier, TEXT("MUTABLE")) != 0;
	}

	static bool IndependentFault(const TCHAR* Operation, const TCHAR* Qualifier, const TCHAR* Source)
	{
		if (IndependentReject(Operation, Qualifier))
		{
			return false;
		}
		if (FCString::Strcmp(Source, TEXT("NULL")) != 0)
		{
			return false;
		}
		return FCString::Strcmp(Operation, TEXT("MEMBER_ACCESS")) == 0
			|| FCString::Strcmp(Operation, TEXT("CAST")) == 0
			|| FCString::Strcmp(Operation, TEXT("ALIAS_MUTATION")) == 0;
	}

	static FString IndependentNeedle(const TCHAR* Operation, const TCHAR* Qualifier, const TCHAR* Source)
	{
		if (FCString::Strcmp(Qualifier, TEXT("CONST_REMOVAL_INVALID")) == 0)
		{
			return TEXT("RequireMutable(Source)");
		}
		if (FCString::Strcmp(Qualifier, TEXT("CONST_INPUT")) == 0)
		{
			return TEXT("& in Source");
		}
		if (FCString::Strcmp(Operation, TEXT("INITIALIZE")) == 0)
		{
			return TEXT("Alias = Source;");
		}
		if (FCString::Strcmp(Operation, TEXT("ASSIGN")) == 0)
		{
			return TEXT("Alias = Source;");
		}
		if (FCString::Strcmp(Operation, TEXT("PASS")) == 0)
		{
			return TEXT("ObserveReference(Source)");
		}
		if (FCString::Strcmp(Operation, TEXT("RETURN")) == 0)
		{
			return FCString::Strcmp(Qualifier, TEXT("MUTABLE")) == 0
				? TEXT("ReturnReference(Source)")
				: TEXT("ReturnConstReference(Source)");
		}
		if (FCString::Strcmp(Operation, TEXT("IDENTITY")) == 0)
		{
			return TEXT("Source == Alias");
		}
		if (FCString::Strcmp(Operation, TEXT("NULL_COMPARE")) == 0)
		{
			return TEXT("nullptr");
		}
		if (FCString::Strcmp(Operation, TEXT("CAST")) == 0)
		{
			return FCString::Strcmp(Source, TEXT("DERIVED_VIEW")) == 0 ? TEXT("opImplCast()") : TEXT("opCast()");
		}
		if (FCString::Strcmp(Operation, TEXT("MEMBER_ACCESS")) == 0)
		{
			return TEXT("Source.GetValue()");
		}
		if (FCString::Strcmp(Operation, TEXT("ALIAS_MUTATION")) == 0)
		{
			return TEXT("Alias.SetValue(77)");
		}
		return TEXT("MakeRefRoot(11)");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kOperations[] = {
			TEXT("INITIALIZE"), TEXT("ASSIGN"), TEXT("PASS"), TEXT("RETURN"), TEXT("IDENTITY"),
			TEXT("NULL_COMPARE"), TEXT("CAST"), TEXT("MEMBER_ACCESS"), TEXT("ALIAS_MUTATION")};
		static const TCHAR* const kQualifiers[] = {
			TEXT("MUTABLE"), TEXT("CONST_OBJECT"), TEXT("CONST_INPUT"), TEXT("CONST_REMOVAL_INVALID")};
		static const TCHAR* const kSources[] = {
			TEXT("NEW_LOCAL"), TEXT("FIELD"), TEXT("PARAMETER"), TEXT("RETURN"),
			TEXT("BASE_VIEW"), TEXT("DERIVED_VIEW"), TEXT("NATIVE_OBJECT"), TEXT("NULL")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(288);
		for (int32 Index = 0; Index < 288; ++Index)
		{
			const TCHAR* const Operation = kOperations[Index / 32];
			const TCHAR* const Qualifier = kQualifiers[(Index / 8) % 4];
			const TCHAR* const Source = kSources[Index % 8];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-REF-SOURCE-OP-%s-%s-%s"), Operation, Qualifier, Source);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Operation, Qualifier);
			Cell.bFault = IndependentFault(Operation, Qualifier, Source);
			Cell.Expected = (Cell.bReject || Cell.bFault) ? 0 : 1;
			Cell.Needle = IndependentNeedle(Operation, Qualifier, Source);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.RefSourceOpGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][RefSourceOpGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::ERefSourceOpOperation;
	using AngelscriptTest::Generate::ERefSourceOpQualifier;
	using AngelscriptTest::Generate::ERefSourceOpSource;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FRefSourceOpGenerator;
	using AngelscriptTest::Generate::FRefSourceOpParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FRefSourceOpGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-REF-SOURCE-OP"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangRefSourceOpInitializeMutableNewLocal"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("RefSourceOpGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("RefSourceOpGenerator dump path=%s cases=288 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (200));
	REQUIRE((Cases.Num()) == (288));
	REQUIRE((RejectIds.Num()) == (88));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK((CountOccurrences(Aggregate, TEXT("int ObserveReference"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("struct FReferenceFieldOwner"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("FRefRoot ProvideReference"))) == (1));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/RefSourceOpGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 FaultCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
		CHECK(CaseSource.Contains(Expected.Needle));
		if (Expected.bReject)
		{
			++RejectCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString()));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::SourceOnly);
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(RejectIds.Contains(Expected.CaseId));
			CHECK((Generator.BuildRejectSource(Expected.CaseId)) == (CaseSource));
		}
		else if (Expected.bFault)
		{
			++FaultCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK((Cases[Index].ExpectedException) == (FString(TEXT("Null pointer access"))));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (1));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (1));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}
	CHECK((RejectCount) == (88));
	CHECK((FaultCount) == (7));

	FRefSourceOpParams DefaultParams;
	CHECK(Generator.BuildReferenceIdentitySource(DefaultParams).Contains(TEXT("int Entry()")));
	FRefSourceOpParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildReferenceIdentitySource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildReferenceIdentitySource(ProbeParams).IsEmpty());
	FRefSourceOpParams RejectParams;
	RejectParams.Qualifier = ERefSourceOpQualifier::ConstRemovalInvalid;
	CHECK(Generator.BuildReferenceIdentitySource(RejectParams).IsEmpty());
	DefaultParams.Operation = static_cast<ERefSourceOpOperation>(9);
	CHECK(Generator.BuildReferenceIdentitySource(DefaultParams).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-REF-SOURCE-OP-"))) == (288));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (88));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/RefSourceOpGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("RefSourceOpGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestConvValueObjectGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ConvValueObjectGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString FormNeedle;
	int32 Expected = 0;
	bool bReject = false;
};

static bool IndependentExplicitForm(const TCHAR* Form)
{
	return FCString::Strcmp(Form, TEXT("EXPLICIT_CAST")) == 0
		|| FCString::Strcmp(Form, TEXT("DIRECT_CONSTRUCTOR")) == 0;
}

static bool IndependentImplicitPath(const TCHAR* Availability, const TCHAR* Target)
{
	if (FCString::Strcmp(Target, TEXT("SAME_VALUE")) == 0)
	{
		return true;
	}
	if (FCString::Strcmp(Target, TEXT("OTHER_VALUE")) == 0)
	{
		return FCString::Strcmp(Availability, TEXT("IMPLICIT_CONSTRUCTOR")) == 0
			|| FCString::Strcmp(Availability, TEXT("IMPLICIT_OPERATOR")) == 0
			|| FCString::Strcmp(Availability, TEXT("CONSTRUCTOR_AND_OPERATOR")) == 0;
	}
	return FCString::Strcmp(Availability, TEXT("IMPLICIT_OPERATOR")) == 0
		|| FCString::Strcmp(Availability, TEXT("CONSTRUCTOR_AND_OPERATOR")) == 0;
}

static bool IndependentExplicitPath(const TCHAR* Availability, const TCHAR* Target)
{
	if (FCString::Strcmp(Target, TEXT("SAME_VALUE")) == 0)
	{
		return true;
	}
	if (FCString::Strcmp(Target, TEXT("OTHER_VALUE")) == 0)
	{
		return FCString::Strcmp(Availability, TEXT("NONE")) != 0;
	}
	return FCString::Strcmp(Availability, TEXT("IMPLICIT_OPERATOR")) == 0
		|| FCString::Strcmp(Availability, TEXT("EXPLICIT_OPERATOR")) == 0
		|| FCString::Strcmp(Availability, TEXT("CONSTRUCTOR_AND_OPERATOR")) == 0;
}

static bool IndependentCompile(const TCHAR* Availability, const TCHAR* Target, const TCHAR* Form, const TCHAR* Outcome)
{
	if (FCString::Strcmp(Outcome, TEXT("AMBIGUOUS")) == 0 || FCString::Strcmp(Outcome, TEXT("REJECTED")) == 0)
	{
		return false;
	}
	return IndependentExplicitForm(Form)
		? IndependentExplicitPath(Availability, Target)
		: IndependentImplicitPath(Availability, Target);
}

static int32 IndependentExpected(const TCHAR* Availability, const TCHAR* Target)
{
	if (FCString::Strcmp(Target, TEXT("SAME_VALUE")) == 0)
	{
		return 7;
	}
	if (FCString::Strcmp(Target, TEXT("OTHER_VALUE")) == 0)
	{
		if (FCString::Strcmp(Availability, TEXT("IMPLICIT_CONSTRUCTOR")) == 0
			|| FCString::Strcmp(Availability, TEXT("EXPLICIT_CONSTRUCTOR")) == 0
			|| FCString::Strcmp(Availability, TEXT("CONSTRUCTOR_AND_OPERATOR")) == 0)
		{
			return 107;
		}
		return FCString::Strcmp(Availability, TEXT("IMPLICIT_OPERATOR")) == 0 ? 207 : 307;
	}
	if (FCString::Strcmp(Target, TEXT("BOOL")) == 0)
	{
		return FCString::Strcmp(Availability, TEXT("EXPLICIT_OPERATOR")) == 0 ? 0 : 1;
	}
	return FCString::Strcmp(Availability, TEXT("EXPLICIT_OPERATOR")) == 0 ? 307 : 207;
}

static FString IndependentFormNeedle(const TCHAR* Form, const TCHAR* Outcome)
{
	if (FCString::Strcmp(Outcome, TEXT("AMBIGUOUS")) == 0)
	{
		return TEXT("SelectValueAmbiguity");
	}
	if (FCString::Strcmp(Outcome, TEXT("REJECTED")) == 0)
	{
		return TEXT("RejectValueConversion");
	}
	if (FCString::Strcmp(Form, TEXT("ASSIGNMENT")) == 0)
	{
		return TEXT("TargetValue = SourceValue;");
	}
	if (FCString::Strcmp(Form, TEXT("INITIALIZER")) == 0)
	{
		return TEXT("TargetValue = SourceValue;");
	}
	if (FCString::Strcmp(Form, TEXT("ARGUMENT")) == 0)
	{
		return TEXT("ObserveValueConversion");
	}
	if (FCString::Strcmp(Form, TEXT("RETURN")) == 0)
	{
		return TEXT("ReturnValueConversionTarget");
	}
	if (FCString::Strcmp(Form, TEXT("EXPLICIT_CAST")) == 0)
	{
		return TEXT("TargetValue = ");
	}
	return TEXT("TargetValue(SourceValue);");
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kAvailability[] = {
		TEXT("IMPLICIT_CONSTRUCTOR"), TEXT("EXPLICIT_CONSTRUCTOR"), TEXT("IMPLICIT_OPERATOR"),
		TEXT("EXPLICIT_OPERATOR"), TEXT("CONSTRUCTOR_AND_OPERATOR"), TEXT("NONE")};
	static const TCHAR* const kTargets[] = {
		TEXT("SAME_VALUE"), TEXT("OTHER_VALUE"), TEXT("INT"), TEXT("FLOAT64"), TEXT("BOOL")};
	static const TCHAR* const kForms[] = {
		TEXT("ASSIGNMENT"), TEXT("INITIALIZER"), TEXT("ARGUMENT"),
		TEXT("RETURN"), TEXT("EXPLICIT_CAST"), TEXT("DIRECT_CONSTRUCTOR")};
	static const TCHAR* const kOutcomes[] = {
		TEXT("DIRECT"), TEXT("SELECTED"), TEXT("AMBIGUOUS"), TEXT("REJECTED")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(720);
	for (int32 Index = 0; Index < 720; ++Index)
	{
		const TCHAR* const Availability = kAvailability[Index / 120];
		const TCHAR* const Target = kTargets[(Index / 24) % 5];
		const TCHAR* const Form = kForms[(Index / 4) % 6];
		const TCHAR* const Outcome = kOutcomes[Index % 4];
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-CONV-VALUE-OBJECT-%s-%s-%s-%s"),
			Availability,
			Target,
			Form,
			Outcome);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = !IndependentCompile(Availability, Target, Form, Outcome);
		Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Availability, Target);
		Cell.FormNeedle = IndependentFormNeedle(Form, Outcome);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ConvValueObjectGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ConvValueObjectGenerator]")
{
	using namespace ConvValueObjectGeneratorTestHelpers;

	using AngelscriptTest::Generate::EConvValueObjectAvailability;
	using AngelscriptTest::Generate::EConvValueObjectForm;
	using AngelscriptTest::Generate::EConvValueObjectOutcome;
	using AngelscriptTest::Generate::EConvValueObjectTarget;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FConvValueObjectGenerator;
	using AngelscriptTest::Generate::FConvValueObjectParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FConvValueObjectGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CONV-VALUE-OBJECT")));
	CHECK(MakeCanonicalEntryName(TEXT("LANG-CONV-VALUE-OBJECT-IMPLICIT_CONSTRUCTOR-SAME_VALUE-ASSIGNMENT-DIRECT")) == FString(TEXT("EntryLangConvValueObjectImplicitConstructorSameValueAssignmentDirect")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile = AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ConvValueObjectGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ConvValueObjectGenerator dump path=%s cases=720 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 200);
	REQUIRE(Cases.Num() == 720);
	CHECK(RejectIds.Num() == 520);

	int32 RejectCount = 0;
	const TCHAR* const ZeroCaseId = TEXT("LANG-CONV-VALUE-OBJECT-EXPLICIT_OPERATOR-BOOL-EXPLICIT_CAST-DIRECT");
	bool bFoundZero = false;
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
			CHECK(RejectSource.Contains(Expected.FormNeedle));
			CHECK(Generator.BuildCaseSource(Expected.CaseId) == RejectSource);
		}
		else
		{
			CHECK(Cases[Index].EntryDeclaration == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			if (Expected.CaseId == ZeroCaseId)
			{
				bFoundZero = true;
				CHECK(Expected.Expected == 0);
			}
		}
	}
	CHECK(RejectCount == 520);
	CHECK(bFoundZero);

	const TCHAR* const ProbeCaseId = TEXT("LANG-CONV-VALUE-OBJECT-IMPLICIT_CONSTRUCTOR-SAME_VALUE-ASSIGNMENT-DIRECT");
	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK(OwnedAgain == OwnedCase);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangConvValueObjectImplicitConstructorSameValueAssignmentDirect()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangConvValueObjectImplicitConstructorSameValueAssignmentDirect()")));
	CHECK(OwnedCase.Contains(TEXT("SourceValue(7);")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FConvValueObjectParams DefaultParams;
	const FString DefaultSingle = Generator.BuildValueObjectConversionSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FConvValueObjectParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildValueObjectConversionSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	const FString Representative = LoadGold(TEXT("LanguageGenerators/ConvValueObjectGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(TEXT("SourceValue(7);")));
		CHECK(GeneratedBody.Contains(Expected.FormNeedle));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FConvValueObjectParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildValueObjectConversionSource(InvalidName).IsEmpty());
	FConvValueObjectParams InvalidEnum = DefaultParams;
	InvalidEnum.Availability = static_cast<EConvValueObjectAvailability>(6);
	CHECK(Generator.BuildValueObjectConversionSource(InvalidEnum).IsEmpty());
	FConvValueObjectParams RejectParams = DefaultParams;
	RejectParams.Outcome = EConvValueObjectOutcome::Rejected;
	CHECK(Generator.BuildValueObjectConversionSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CONV-NUMERIC-INT8-INT8-ASSIGNMENT-ZERO")).IsEmpty());
	CHECK(Generator.BuildRejectSource(ProbeCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);
	CHECK(Generator.GetExpected(ZeroCaseId) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == ExpectedCells[0].Expected);

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/ConvValueObjectGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\ConvValueObjectGenerator.as"))));
	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CONV-VALUE-OBJECT-")) == 720);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 520);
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

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/ConvValueObjectGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ConvValueObjectGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

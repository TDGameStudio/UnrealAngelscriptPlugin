#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestConvObjectCastGenerator.h"
#include "GeneratedCaseExport.h"
#include "GeneratedCaseTestSupport.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ConvObjectCastGeneratorTestHelpers
{
struct FExpectedCell
{
	FString CaseId;
	FString EntryName;
	FString FactoryNeedle;
	FString FormNeedle;
	int32 Expected = 0;
	bool bReject = false;
};

static bool IndependentImplicit(const TCHAR* Source, const TCHAR* Target)
{
	return FCString::Strcmp(Source, Target) == 0 || FCString::Strcmp(Target, TEXT("BASE")) == 0;
}

static bool IndependentCompile(const TCHAR* Source, const TCHAR* Target, const TCHAR* Form)
{
	if (FCString::Strcmp(Form, TEXT("EXPLICIT_CAST")) == 0)
	{
		return IndependentImplicit(Source, Target)
			|| (FCString::Strcmp(Source, TEXT("BASE")) == 0 && FCString::Strcmp(Target, TEXT("BASE")) != 0);
	}
	return IndependentImplicit(Source, Target);
}

static bool IndependentVisible(const TCHAR* Kind, const TCHAR* View)
{
	if (FCString::Strcmp(Kind, TEXT("NULL")) == 0)
	{
		return false;
	}
	if (FCString::Strcmp(View, TEXT("BASE")) == 0)
	{
		return true;
	}
	return (FCString::Strcmp(Kind, TEXT("DERIVED")) == 0 && FCString::Strcmp(View, TEXT("DERIVED")) == 0)
		|| (FCString::Strcmp(Kind, TEXT("UNRELATED")) == 0 && FCString::Strcmp(View, TEXT("UNRELATED")) == 0);
}

static int32 IndependentExpected(const TCHAR* Kind, const TCHAR* Source, const TCHAR* Target)
{
	if (!IndependentVisible(Kind, Source) || !IndependentVisible(Kind, Target))
	{
		return -1;
	}
	if (FCString::Strcmp(Kind, TEXT("BASE")) == 0)
	{
		return 1001;
	}
	if (FCString::Strcmp(Kind, TEXT("DERIVED")) == 0)
	{
		return 2001;
	}
	return 3001;
}

static FString IndependentFactory(const TCHAR* Kind)
{
	if (FCString::Strcmp(Kind, TEXT("BASE")) == 0)
	{
		return TEXT("MakeObjectCastBase()");
	}
	if (FCString::Strcmp(Kind, TEXT("DERIVED")) == 0)
	{
		return TEXT("MakeObjectCastDerived()");
	}
	if (FCString::Strcmp(Kind, TEXT("UNRELATED")) == 0)
	{
		return TEXT("MakeObjectCastUnrelated()");
	}
	return TEXT("MakeObjectCastNull()");
}

static FString IndependentFormNeedle(const TCHAR* Form, const TCHAR* TargetType, const TCHAR* TargetSuffix)
{
	if (FCString::Strcmp(Form, TEXT("ASSIGNMENT")) == 0)
	{
		return TEXT("TargetValue = SourceValue;");
	}
	if (FCString::Strcmp(Form, TEXT("INITIALIZER")) == 0)
	{
		return FString::Printf(TEXT("%s TargetValue = SourceValue;"), TargetType);
	}
	if (FCString::Strcmp(Form, TEXT("ARGUMENT")) == 0)
	{
		return TEXT("return ObserveObjectCastTarget(");
	}
	if (FCString::Strcmp(Form, TEXT("RETURN")) == 0)
	{
		return FString::Printf(TEXT("TargetValue = ReturnObjectCast%s(SourceValue);"), TargetSuffix);
	}
	return FString::Printf(TEXT("TargetValue = cast<%s>(SourceValue);"), TargetType);
}

static TArray<FExpectedCell> BuildExpectedCells()
{
	static const TCHAR* const kKinds[] = {TEXT("BASE"), TEXT("DERIVED"), TEXT("UNRELATED"), TEXT("NULL")};
	static const TCHAR* const kViews[] = {TEXT("BASE"), TEXT("DERIVED"), TEXT("UNRELATED")};
	static const TCHAR* const kForms[] = {
		TEXT("ASSIGNMENT"), TEXT("INITIALIZER"), TEXT("ARGUMENT"), TEXT("RETURN"), TEXT("EXPLICIT_CAST")};
	static const TCHAR* const kViewTypes[] = {TEXT("FObjectCastBase"), TEXT("FObjectCastDerived"), TEXT("FObjectCastUnrelated")};
	static const TCHAR* const kSuffixes[] = {TEXT("Base"), TEXT("Derived"), TEXT("Unrelated")};

	TArray<FExpectedCell> Cells;
	Cells.SetNum(180);
	for (int32 Index = 0; Index < 180; ++Index)
	{
		const int32 KindIndex = Index / 45;
		const int32 SourceIndex = (Index / 15) % 3;
		const int32 TargetIndex = (Index / 5) % 3;
		const int32 FormIndex = Index % 5;
		FExpectedCell& Cell = Cells[Index];
		Cell.CaseId = FString::Printf(
			TEXT("LANG-CONV-OBJECT-CAST-%s-%s-%s-%s"),
			kKinds[KindIndex],
			kViews[SourceIndex],
			kViews[TargetIndex],
			kForms[FormIndex]);
		Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
		Cell.bReject = !IndependentCompile(kViews[SourceIndex], kViews[TargetIndex], kForms[FormIndex]);
		Cell.Expected = Cell.bReject
			? 0
			: IndependentExpected(kKinds[KindIndex], kViews[SourceIndex], kViews[TargetIndex]);
		Cell.FactoryNeedle = IndependentFactory(kKinds[KindIndex]);
		Cell.FormNeedle = IndependentFormNeedle(kForms[FormIndex], kViewTypes[TargetIndex], kSuffixes[TargetIndex]);
	}
	return Cells;
}


}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.ConvObjectCastGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][ConvObjectCastGenerator]")
{
	using namespace ConvObjectCastGeneratorTestHelpers;

	using AngelscriptTest::Generate::EConvObjectCastForm;
	using AngelscriptTest::Generate::EConvObjectCastKind;
	using AngelscriptTest::Generate::EConvObjectCastView;
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::FConvObjectCastGenerator;
	using AngelscriptTest::Generate::FConvObjectCastParams;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FConvObjectCastGenerator Generator;
	CHECK(FString(Generator.GetProductId()) == FString(TEXT("LANG-CONV-OBJECT-CAST")));
	CHECK(MakeCanonicalEntryName(TEXT("LANG-CONV-OBJECT-CAST-BASE-BASE-BASE-ASSIGNMENT")) == FString(TEXT("EntryLangConvObjectCastBaseBaseBaseAssignment")));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile = AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("ConvObjectCastGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("ConvObjectCastGenerator dump path=%s cases=180 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK(CaseCount == 108);
	REQUIRE(Cases.Num() == 180);
	CHECK(RejectIds.Num() == 72);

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
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::RequiresHostSetup);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK(Cases[Index].ExpectedReturn.Get(MIN_int32) == Expected.Expected);
			CHECK(Generator.GetExpected(Expected.CaseId) == Expected.Expected);
			CHECK(Cases[Index].ExecutionNotes.Contains(TEXT("MakeObjectCast")));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
	}
	CHECK(RejectCount == 72);

	const TCHAR* const ProbeCaseId = TEXT("LANG-CONV-OBJECT-CAST-BASE-BASE-BASE-ASSIGNMENT");
	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK(OwnedAgain == OwnedCase);
	CHECK(RepeatAggregate == Aggregate);
	CHECK(OwnedCase.Contains(TEXT("int EntryLangConvObjectCastBaseBaseBaseAssignment()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangConvObjectCastBaseBaseBaseAssignment()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));
	CHECK(CountOccurrences(Aggregate, TEXT("int ObserveObjectCastTarget(FObjectCastBase Value)")) == 1);

	FConvObjectCastParams DefaultParams;
	const FString DefaultSingle = Generator.BuildObjectCastSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));

	FConvObjectCastParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	const FString ProbeSource = Generator.BuildObjectCastSource(ProbeParams);
	CHECK(ProbeSource.Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(ProbeSource.Contains(TEXT("int Entry()")));

	const FString Representative = LoadGold(TEXT("LanguageGenerators/ConvObjectCastGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		CHECK(GeneratedBody.Contains(Expected.FactoryNeedle));
		CHECK(GeneratedBody.Contains(Expected.FormNeedle));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK(GeneratedBody == GoldBody);
		}
	}

	FConvObjectCastParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildObjectCastSource(InvalidName).IsEmpty());
	FConvObjectCastParams InvalidEnum = DefaultParams;
	InvalidEnum.Kind = static_cast<EConvObjectCastKind>(4);
	CHECK(Generator.BuildObjectCastSource(InvalidEnum).IsEmpty());
	FConvObjectCastParams RejectParams = DefaultParams;
	RejectParams.Source = EConvObjectCastView::Base;
	RejectParams.Target = EConvObjectCastView::Derived;
	CHECK(Generator.BuildObjectCastSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-CONV-NUMERIC-INT8-INT8-ASSIGNMENT-ZERO")).IsEmpty());
	CHECK(Generator.BuildRejectSource(ProbeCaseId).IsEmpty());
	CHECK(Generator.GetExpected(TEXT("UNKNOWN-CASE")) == 0);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK(Relisted[0].CaseId == ExpectedCells[0].CaseId);
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK(Relisted[0].ExpectedReturn.Get(MIN_int32) == ExpectedCells[0].Expected);

	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/ConvObjectCastGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\ConvObjectCastGenerator.as"))));
	{ INFO(TCHAR_TO_UTF8(*WriteError)); CHECK(bWroteDump); }
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK(ReadBack == Dump);
	CHECK(CountOccurrences(Dump, TEXT("// Case: LANG-CONV-OBJECT-CAST-")) == 180);
	CHECK(CountOccurrences(Dump, TEXT("// Reject module")) == 72);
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
		TEXT("C:/no-such-root/ConvObjectCastGenerator.as"), Dump, ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("ConvObjectCastGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK(SiblingRead == FString(TEXT("keep\n")));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

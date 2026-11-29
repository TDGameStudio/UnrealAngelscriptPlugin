#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestPropVisibilityGenerator.h"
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
		bool bHost = false;
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-PROP-VISIBILITY-OWNER_METHOD-READ-DEFAULT");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentOwner(const TCHAR* Path)
	{
		return FCString::Strcmp(Path, TEXT("OWNER_METHOD")) == 0
			|| FCString::Strcmp(Path, TEXT("OWNER_CONSTRUCTOR")) == 0
			|| FCString::Strcmp(Path, TEXT("OWNER_DESTRUCTOR")) == 0
			|| FCString::Strcmp(Path, TEXT("ACCESSOR_BODY")) == 0;
	}

	static bool IndependentDerived(const TCHAR* Path)
	{
		return FCString::Strcmp(Path, TEXT("DIRECT_DERIVED")) == 0
			|| FCString::Strcmp(Path, TEXT("DEEP_DERIVED")) == 0
			|| FCString::Strcmp(Path, TEXT("BASE_VIEW_FROM_DERIVED")) == 0;
	}

	static bool IndependentReject(const TCHAR* Path, const TCHAR* Visibility)
	{
		if (IndependentOwner(Path))
		{
			return false;
		}
		if (IndependentDerived(Path))
		{
			return FCString::Strcmp(Visibility, TEXT("PRIVATE")) == 0;
		}
		return FCString::Strcmp(Visibility, TEXT("DEFAULT")) != 0;
	}

	static FString IndependentNeedle(const TCHAR* Path, const TCHAR* Operation)
	{
		if (FCString::Strcmp(Path, TEXT("OWNER_METHOD")) == 0)
		{
			return TEXT("return Receiver.ProbeOwnerMethod();");
		}
		if (FCString::Strcmp(Path, TEXT("OWNER_CONSTRUCTOR")) == 0)
		{
			return TEXT("return Receiver.ConstructorObservation;");
		}
		if (FCString::Strcmp(Path, TEXT("OWNER_DESTRUCTOR")) == 0)
		{
			return TEXT("return ReadPropertyVisibilityDestructor();");
		}
		if (FCString::Strcmp(Path, TEXT("ACCESSOR_BODY")) == 0)
		{
			return FCString::Strcmp(Operation, TEXT("READ")) == 0
				? TEXT("return Receiver.ExplicitReadAccessor();")
				: TEXT("Receiver.ExplicitWriteAccessor();");
		}
		if (FCString::Strcmp(Path, TEXT("DIRECT_DERIVED")) == 0)
		{
			return TEXT("return Receiver.ProbeDirectDerived();");
		}
		if (FCString::Strcmp(Path, TEXT("DEEP_DERIVED")) == 0)
		{
			return TEXT("return Receiver.ProbeDeepDerived();");
		}
		if (FCString::Strcmp(Path, TEXT("UNRELATED_TYPE")) == 0)
		{
			return TEXT("return Observer.ProbeUnrelated(Receiver);");
		}
		if (FCString::Strcmp(Path, TEXT("BASE_VIEW_FROM_DERIVED")) == 0)
		{
			return TEXT("return Receiver.ProbeBaseView(BaseView);");
		}
		return FCString::Strcmp(Operation, TEXT("READ")) == 0
			? TEXT("int Observed = Receiver.VisibleValue;")
			: TEXT("Receiver.VisibleValue = 67;");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kPaths[] = {
			TEXT("OWNER_METHOD"), TEXT("OWNER_CONSTRUCTOR"), TEXT("OWNER_DESTRUCTOR"), TEXT("ACCESSOR_BODY"),
			TEXT("DIRECT_DERIVED"), TEXT("DEEP_DERIVED"), TEXT("UNRELATED_TYPE"), TEXT("GLOBAL_SAME_MODULE"),
			TEXT("BASE_VIEW_FROM_DERIVED"), TEXT("DERIVED_VIEW_FROM_GLOBAL")};
		static const TCHAR* const kOps[] = {TEXT("READ"), TEXT("WRITE")};
		static const TCHAR* const kVis[] = {TEXT("DEFAULT"), TEXT("PRIVATE"), TEXT("PROTECTED")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(60);
		for (int32 Index = 0; Index < 60; ++Index)
		{
			const TCHAR* const Path = kPaths[Index / 6];
			const TCHAR* const Operation = kOps[(Index / 3) % 2];
			const TCHAR* const Visibility = kVis[Index % 3];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-PROP-VISIBILITY-%s-%s-%s"), Path, Operation, Visibility);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Path, Visibility);
			Cell.Expected = Cell.bReject ? 0 : (FCString::Strcmp(Operation, TEXT("READ")) == 0 ? 41 : 67);
			Cell.Needle = IndependentNeedle(Path, Operation);
			Cell.bHost = FCString::Strcmp(Path, TEXT("OWNER_DESTRUCTOR")) == 0;
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.PropVisibilityGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][PropVisibilityGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EPropVisibilityAccessPath;
	using AngelscriptTest::Generate::EPropVisibilityVisibility;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FPropVisibilityGenerator;
	using AngelscriptTest::Generate::FPropVisibilityParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FPropVisibilityGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-PROP-VISIBILITY"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangPropVisibilityOwnerMethodReadDefault"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("PropVisibilityGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("PropVisibilityGenerator dump path=%s cases=60 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (42));
	REQUIRE((Cases.Num()) == (60));
	REQUIRE((RejectIds.Num()) == (18));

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
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
	}
	CHECK((RejectCount) == (18));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangPropVisibilityOwnerMethodReadDefault()")));
	CHECK((CountOccurrences(Aggregate, TEXT("int VisibilityDestructorObservation = -1;"))) == (1));

	FPropVisibilityParams DefaultParams;
	CHECK(Generator.BuildPropertyVisibilitySource(DefaultParams).Contains(TEXT("int Entry()")));
	FPropVisibilityParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildPropertyVisibilitySource(ProbeParams).Contains(TEXT("int ProbeEntry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/PropVisibilityGenerator/RepresentativeSources.as"));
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
		CHECK(Aggregate.Contains(FString::Printf(TEXT("class FVisibilityOwner_%s\n"), *Expected.EntryName)));
		if (Representative.Contains(FString::Printf(TEXT("int %s()"), *Expected.EntryName)))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FPropVisibilityParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildPropertyVisibilitySource(InvalidName).IsEmpty());
	FPropVisibilityParams InvalidEnum = DefaultParams;
	InvalidEnum.AccessPath = static_cast<EPropVisibilityAccessPath>(10);
	CHECK(Generator.BuildPropertyVisibilitySource(InvalidEnum).IsEmpty());
	FPropVisibilityParams RejectParams = DefaultParams;
	RejectParams.AccessPath = EPropVisibilityAccessPath::UnrelatedType;
	RejectParams.Visibility = EPropVisibilityVisibility::Private;
	CHECK(Generator.BuildPropertyVisibilitySource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (41));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-PROP-VISIBILITY-"))) == (60));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (18));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/PropVisibilityGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("PropVisibilityGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestInhDispatchGenerator.h"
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
	};

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-INH-DISPATCH-BASE-FIELD-DERIVED_OBJECT-DIRECT");

	static int32 IndependentLevel(const TCHAR* Depth)
	{
		if (FCString::Strcmp(Depth, TEXT("TWO_LEVELS")) == 0)
		{
			return 2;
		}
		if (FCString::Strcmp(Depth, TEXT("THREE_LEVELS")) == 0)
		{
			return 3;
		}
		if (FCString::Strcmp(Depth, TEXT("DEEP")) == 0)
		{
			return 8;
		}
		return 1;
	}

	static bool IndependentExplicitBase(const TCHAR* View, const TCHAR* Invocation)
	{
		return FCString::Strcmp(View, TEXT("EXPLICIT_BASE")) == 0
			|| FCString::Strcmp(Invocation, TEXT("EXPLICIT_BASE")) == 0;
	}

	static int32 IndependentExpected(const TCHAR* Depth, const TCHAR* Member, const TCHAR* View, const TCHAR* Invocation)
	{
		const int32 Level = IndependentLevel(Depth);
		if (FCString::Strcmp(Member, TEXT("NONVIRTUAL_METHOD")) == 0)
		{
			return 100;
		}
		if (IndependentExplicitBase(View, Invocation))
		{
			if (FCString::Strcmp(Member, TEXT("FIELD")) == 0)
			{
				return 701;
			}
			if (FCString::Strcmp(Member, TEXT("SETTER_METHOD")) == 0)
			{
				return 107;
			}
			return 100;
		}
		if (FCString::Strcmp(Member, TEXT("FIELD")) == 0)
		{
			return FCString::Strcmp(Invocation, TEXT("VIRTUAL_ROUTE")) == 0 ? 701 + Level * 10 : 701;
		}
		if (FCString::Strcmp(Member, TEXT("SETTER_METHOD")) == 0)
		{
			return 100 + Level * 100 + 7;
		}
		return 100 + Level * 100;
	}

	static FString IndependentNeedle(const TCHAR* Member)
	{
		if (FCString::Strcmp(Member, TEXT("FIELD")) == 0)
		{
			return TEXT("DispatchField");
		}
		if (FCString::Strcmp(Member, TEXT("SETTER_METHOD")) == 0)
		{
			return TEXT("SetValue(7)");
		}
		if (FCString::Strcmp(Member, TEXT("NONVIRTUAL_METHOD")) == 0)
		{
			return TEXT("StableValue");
		}
		if (FCString::Strcmp(Member, TEXT("GETTER_METHOD")) == 0)
		{
			return TEXT("GetValue");
		}
		if (FCString::Strcmp(Member, TEXT("OVERRIDE")) == 0)
		{
			return TEXT("OverrideValue");
		}
		return TEXT("VirtualValue");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kDepths[] = {TEXT("BASE"), TEXT("TWO_LEVELS"), TEXT("THREE_LEVELS"), TEXT("DEEP")};
		static const TCHAR* const kMembers[] = {
			TEXT("FIELD"), TEXT("NONVIRTUAL_METHOD"), TEXT("VIRTUAL_METHOD"), TEXT("OVERRIDE"),
			TEXT("GETTER_METHOD"), TEXT("SETTER_METHOD")};
		static const TCHAR* const kViews[] = {
			TEXT("DERIVED_OBJECT"), TEXT("BASE_VIEW"), TEXT("EXPLICIT_BASE"), TEXT("OWNER"), TEXT("DERIVED_IMPL")};
		static const TCHAR* const kInvocations[] = {TEXT("DIRECT"), TEXT("VIRTUAL_ROUTE"), TEXT("EXPLICIT_BASE")};
		TArray<FExpectedCell> Cells;
		Cells.SetNum(360);
		for (int32 Index = 0; Index < 360; ++Index)
		{
			const TCHAR* const Depth = kDepths[Index / 90];
			const TCHAR* const Member = kMembers[(Index / 15) % 6];
			const TCHAR* const View = kViews[(Index / 3) % 5];
			const TCHAR* const Invocation = kInvocations[Index % 3];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-INH-DISPATCH-%s-%s-%s-%s"),
				Depth,
				Member,
				View,
				Invocation);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.Expected = IndependentExpected(Depth, Member, View, Invocation);
			Cell.Needle = IndependentNeedle(Member);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.InhDispatchGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][InhDispatchGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EInhDispatchDepth;
	using AngelscriptTest::Generate::EInhDispatchInvocation;
	using AngelscriptTest::Generate::EInhDispatchMember;
	using AngelscriptTest::Generate::EInhDispatchView;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FInhDispatchGenerator;
	using AngelscriptTest::Generate::FInhDispatchParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FInhDispatchGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-INH-DISPATCH"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangInhDispatchBaseFieldDerivedObjectDirect"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("InhDispatchGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("InhDispatchGenerator dump path=%s cases=360 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	CHECK((CaseCount) == (360));
	REQUIRE((Cases.Num()) == (360));

	int32 RejectCount = 0;
	for (int32 Index = 0; Index < ExpectedCells.Num(); ++Index)
	{
		const FExpectedCell& Expected = ExpectedCells[Index];
		CHECK((Cases[Index].CaseId) == (Expected.CaseId));
		CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
		CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
		CHECK(Cases[Index].ExpectedReturn.IsSet());
		CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
		CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
		if (Cases[Index].Outcome == EGeneratedCaseOutcome::CompileReject)
		{
			++RejectCount;
		}
	}
	CHECK((RejectCount) == (0));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangInhDispatchBaseFieldDerivedObjectDirect()")));
	CHECK((CountOccurrences(Aggregate, TEXT("class FDispatchPrimary"))) == (360));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FInhDispatchParams DefaultParams;
	CHECK(Generator.BuildInheritanceDispatchSource(DefaultParams).Contains(TEXT("int Entry()")));
	FInhDispatchParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildInheritanceDispatchSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildInheritanceDispatchSource(ProbeParams).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/InhDispatchGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Generator.BuildCaseSource(Expected.CaseId);
		CHECK(CaseSource.Contains(Expected.Needle));
		FString GeneratedBody;
		CHECK(ExtractFunction(CaseSource, Expected.EntryName, GeneratedBody));
		if (Representative.Contains(Expected.EntryName))
		{
			FString GoldBody;
			CHECK(ExtractFunction(Representative, Expected.EntryName, GoldBody));
			CHECK((GeneratedBody) == (GoldBody));
		}
	}

	FInhDispatchParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildInheritanceDispatchSource(InvalidName).IsEmpty());
	FInhDispatchParams InvalidEnum = DefaultParams;
	InvalidEnum.Depth = static_cast<EInhDispatchDepth>(4);
	CHECK(Generator.BuildInheritanceDispatchSource(InvalidEnum).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-INH-ACCESS-DEFAULT-FIELD-OWNER")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (701));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-INH-DISPATCH-"))) == (360));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (0));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/InhDispatchGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("InhDispatchGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

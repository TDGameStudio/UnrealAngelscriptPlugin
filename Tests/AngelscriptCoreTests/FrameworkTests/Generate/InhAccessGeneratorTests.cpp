#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestInhAccessGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-INH-ACCESS-DEFAULT-FIELD-OWNER");

	static bool IndependentShouldCompile(const TCHAR* Access, const TCHAR* Member, const TCHAR* Site)
	{
		const bool bPrivate = FCString::Strcmp(Access, TEXT("PRIVATE")) == 0;
		const bool bProtected = FCString::Strcmp(Access, TEXT("PROTECTED")) == 0;
		const bool bCtor = FCString::Strcmp(Member, TEXT("CONSTRUCTOR")) == 0;
		if (bCtor && bPrivate && FCString::Strcmp(Site, TEXT("OWNER")) == 0)
		{
			return false;
		}
		if (FCString::Strcmp(Site, TEXT("OWNER")) == 0)
		{
			return true;
		}
		if (bCtor && bProtected
			&& (FCString::Strcmp(Site, TEXT("UNRELATED")) == 0 || FCString::Strcmp(Site, TEXT("GLOBAL")) == 0))
		{
			return true;
		}
		if (FCString::Strcmp(Site, TEXT("DIRECT_DERIVED")) == 0 || FCString::Strcmp(Site, TEXT("DEEP_DERIVED")) == 0)
		{
			return !bPrivate;
		}
		return !bPrivate && !bProtected;
	}

	static int32 IndependentExpected(const TCHAR* Member, const TCHAR* Site)
	{
		if (FCString::Strcmp(Member, TEXT("FIELD")) == 0)
		{
			return 41;
		}
		if (FCString::Strcmp(Member, TEXT("METHOD")) == 0)
		{
			return 42;
		}
		if (FCString::Strcmp(Member, TEXT("GETTER_SETTER_METHOD")) == 0)
		{
			return 43;
		}
		if (FCString::Strcmp(Site, TEXT("UNRELATED")) == 0)
		{
			return 46;
		}
		if (FCString::Strcmp(Site, TEXT("DIRECT_DERIVED")) == 0 || FCString::Strcmp(Site, TEXT("DEEP_DERIVED")) == 0)
		{
			return 48;
		}
		return 47;
	}

	static FString IndependentNeedle(const TCHAR* Member, const TCHAR* Site)
	{
		if (FCString::Strcmp(Member, TEXT("FIELD")) == 0)
		{
			return TEXT("int Value = 41;");
		}
		if (FCString::Strcmp(Member, TEXT("METHOD")) == 0)
		{
			return TEXT("return 42;");
		}
		if (FCString::Strcmp(Member, TEXT("GETTER_SETTER_METHOD")) == 0)
		{
			return TEXT("SetValue(73);");
		}
		if (FCString::Strcmp(Site, TEXT("UNRELATED")) == 0)
		{
			return TEXT("return 46;");
		}
		if (FCString::Strcmp(Site, TEXT("DIRECT_DERIVED")) == 0 || FCString::Strcmp(Site, TEXT("DEEP_DERIVED")) == 0)
		{
			return TEXT("return 48;");
		}
		return TEXT("return 47;");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kAccess[] = {TEXT("DEFAULT"), TEXT("PROTECTED"), TEXT("PRIVATE")};
		static const TCHAR* const kMembers[] = {
			TEXT("FIELD"), TEXT("METHOD"), TEXT("GETTER_SETTER_METHOD"), TEXT("CONSTRUCTOR")};
		static const TCHAR* const kSites[] = {
			TEXT("OWNER"), TEXT("DIRECT_DERIVED"), TEXT("DEEP_DERIVED"), TEXT("UNRELATED"), TEXT("GLOBAL")};
		TArray<FExpectedCell> Cells;
		Cells.SetNum(60);
		for (int32 Index = 0; Index < 60; ++Index)
		{
			const TCHAR* const Access = kAccess[Index / 20];
			const TCHAR* const Member = kMembers[(Index / 5) % 4];
			const TCHAR* const Site = kSites[Index % 5];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-INH-ACCESS-%s-%s-%s"), Access, Member, Site);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = !IndependentShouldCompile(Access, Member, Site);
			Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Member, Site);
			Cell.Needle = IndependentNeedle(Member, Site);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.InhAccessGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][InhAccessGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EInhAccessKind;
	using AngelscriptTest::Generate::EInhAccessMember;
	using AngelscriptTest::Generate::EInhAccessSite;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FInhAccessGenerator;
	using AngelscriptTest::Generate::FInhAccessParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FInhAccessGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-INH-ACCESS"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangInhAccessDefaultFieldOwner"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("InhAccessGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("InhAccessGenerator dump path=%s cases=60 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (37));
	REQUIRE((Cases.Num()) == (60));
	REQUIRE((RejectIds.Num()) == (23));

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
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
		}
	}
	CHECK((RejectCount) == (23));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangInhAccessDefaultFieldOwner()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int EntryLangInhAccessPrivateFieldDirect")));
	CHECK((CountOccurrences(Aggregate, TEXT("class FAccessBase"))) == (37));
	CHECK(Aggregate.Contains(TEXT("FAccessBaseDefaultFieldOwner")));
	CHECK(Aggregate.Contains(TEXT("FAccessBaseDefaultFieldGlobal")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FInhAccessParams DefaultParams;
	CHECK(Generator.BuildInheritanceAccessSource(DefaultParams).Contains(TEXT("int Entry()")));
	FInhAccessParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildInheritanceAccessSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildInheritanceAccessSource(ProbeParams).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/InhAccessGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);
	for (const FExpectedCell& Expected : ExpectedCells)
	{
		const FString CaseSource = Expected.bReject
			? Generator.BuildRejectSource(Expected.CaseId)
			: Generator.BuildCaseSource(Expected.CaseId);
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

	FInhAccessParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildInheritanceAccessSource(InvalidName).IsEmpty());
	FInhAccessParams InvalidEnum = DefaultParams;
	InvalidEnum.Access = static_cast<EInhAccessKind>(3);
	CHECK(Generator.BuildInheritanceAccessSource(InvalidEnum).IsEmpty());
	FInhAccessParams RejectParams = DefaultParams;
	RejectParams.Access = EInhAccessKind::Private;
	RejectParams.Site = EInhAccessSite::DirectDerived;
	CHECK(Generator.BuildInheritanceAccessSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-INH-CAST-MUTABLE-EXACT-ASSIGN")).IsEmpty());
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
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-INH-ACCESS-"))) == (60));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (23));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/InhAccessGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("InhAccessGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

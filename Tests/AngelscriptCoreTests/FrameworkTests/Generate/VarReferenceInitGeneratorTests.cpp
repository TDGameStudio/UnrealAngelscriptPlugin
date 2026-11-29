#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestVarReferenceInitGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId =
		TEXT("LANG-VAR-REFERENCE-INIT-EXPLICIT_TYPE-CONSTRUCTED_LOCAL-SCRIPT_REFERENCE-IDENTITY");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentReject(const TCHAR* Declaration, const TCHAR* Source, const TCHAR* Use)
	{
		if (FCString::Strcmp(Source, TEXT("NULL")) == 0 && FCString::Strcmp(Declaration, TEXT("AUTO")) == 0)
		{
			return true;
		}
		return FCString::Strcmp(Declaration, TEXT("CONST_VIEW")) == 0
			&& FCString::Strcmp(Use, TEXT("MUTATION")) == 0;
	}

	static bool IndependentFault(const TCHAR* Declaration, const TCHAR* Source, const TCHAR* Use)
	{
		return FCString::Strcmp(Source, TEXT("NULL")) == 0
			&& FCString::Strcmp(Declaration, TEXT("EXPLICIT_TYPE")) == 0
			&& FCString::Strcmp(Use, TEXT("MUTATION")) == 0;
	}

	static FString IndependentNeedle(
		const TCHAR* Declaration,
		const TCHAR* Source,
		const TCHAR* Type,
		const TCHAR* Use,
		const FString& EntryName)
	{
		if (FCString::Strcmp(Source, TEXT("PARAMETER")) == 0)
		{
			return FString::Printf(TEXT("Exercise%s("), *EntryName);
		}
		if (FCString::Strcmp(Source, TEXT("FIELD")) == 0)
		{
			return FCString::Strcmp(Type, TEXT("SCRIPT_REFERENCE")) == 0
				? TEXT("FVariableReferenceHolderScript Holder")
				: TEXT("FVariableReferenceHolderNative Holder");
		}
		if (FCString::Strcmp(Source, TEXT("FUNCTION_RETURN")) == 0)
		{
			return TEXT("PassVariableReference(Original)");
		}
		if (FCString::Strcmp(Declaration, TEXT("AUTO")) == 0)
		{
			return TEXT("auto Variable =");
		}
		if (FCString::Strcmp(Declaration, TEXT("CONST_VIEW")) == 0)
		{
			return FCString::Strcmp(Type, TEXT("SCRIPT_REFERENCE")) == 0
				? TEXT("const FScriptCaseReference Variable")
				: TEXT("const FNativeCaseReference Variable");
		}
		if (FCString::Strcmp(Use, TEXT("MUTATION")) == 0)
		{
			return TEXT("Variable.Value += 5;");
		}
		if (FCString::Strcmp(Use, TEXT("ARGUMENT")) == 0)
		{
			return TEXT("ObserveVariableReference(Variable, Original)");
		}
		if (FCString::Strcmp(Use, TEXT("RETURN")) == 0)
		{
			return TEXT("Returned == Original");
		}
		if (FCString::Strcmp(Use, TEXT("NULL_COMPARE")) == 0)
		{
			return TEXT("Variable == nullptr");
		}
		if (FCString::Strcmp(Source, TEXT("NULL")) == 0)
		{
			return TEXT("Original = nullptr;");
		}
		return TEXT("Variable == Original ? 1 : -1");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kDeclarations[] = {TEXT("EXPLICIT_TYPE"), TEXT("AUTO"), TEXT("CONST_VIEW")};
		static const TCHAR* const kSources[] = {
			TEXT("CONSTRUCTED_LOCAL"), TEXT("PARAMETER"), TEXT("FUNCTION_RETURN"), TEXT("FIELD"), TEXT("NULL")};
		static const TCHAR* const kTypes[] = {TEXT("SCRIPT_REFERENCE"), TEXT("NATIVE_REFERENCE")};
		static const TCHAR* const kUses[] = {
			TEXT("IDENTITY"), TEXT("MUTATION"), TEXT("ARGUMENT"), TEXT("RETURN"), TEXT("NULL_COMPARE")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(150);
		for (int32 Index = 0; Index < 150; ++Index)
		{
			const TCHAR* const Declaration = kDeclarations[Index / 50];
			const TCHAR* const Source = kSources[(Index / 10) % 5];
			const TCHAR* const Type = kTypes[(Index / 5) % 2];
			const TCHAR* const Use = kUses[Index % 5];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-VAR-REFERENCE-INIT-%s-%s-%s-%s"),
				Declaration,
				Source,
				Type,
				Use);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Declaration, Source, Use);
			Cell.bFault = IndependentFault(Declaration, Source, Use);
			Cell.Expected = Cell.bReject || Cell.bFault ? 0 : 1;
			Cell.Needle = IndependentNeedle(Declaration, Source, Type, Use, Cell.EntryName);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.VarReferenceInitGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][VarReferenceInitGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EVarRefDecl;
	using AngelscriptTest::Generate::EVarRefSource;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FVarReferenceInitGenerator;
	using AngelscriptTest::Generate::FVarReferenceInitParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FVarReferenceInitGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-VAR-REFERENCE-INIT"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangVarReferenceInitExplicitTypeConstructedLocalScriptReferenceIdentity"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("VarReferenceInitGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(
		LogTemp,
		Display,
		TEXT("VarReferenceInitGenerator dump path=%s cases=150 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (130));
	REQUIRE((Cases.Num()) == (150));
	REQUIRE((RejectIds.Num()) == (20));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/VarReferenceInitGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 FaultCount = 0;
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
			CHECK(RejectSource.Contains(Expected.Needle));
			FString GeneratedBody;
			CHECK(ExtractFunction(RejectSource, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			FString GoldBody;
			if (ExtractFunction(Representative, Expected.EntryName, GoldBody))
			{
				CHECK((GeneratedBody) == (GoldBody));
			}
		}
		else if (Expected.bFault)
		{
			++FaultCount;
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::RuntimeException);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			CHECK((Cases[Index].ExpectedException) == (FString(TEXT("Null pointer access"))));
			CHECK_FALSE(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Generator.GetExpected(Expected.CaseId)) == (0));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			FString GoldBody;
			if (ExtractFunction(Representative, Expected.EntryName, GoldBody))
			{
				CHECK((GeneratedBody) == (GoldBody));
			}
		}
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (1));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (1));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			FString GeneratedBody;
			CHECK(ExtractFunction(Aggregate, Expected.EntryName, GeneratedBody));
			CHECK(GeneratedBody.Contains(Expected.Needle));
			FString GoldBody;
			if (ExtractFunction(Representative, Expected.EntryName, GoldBody))
			{
				CHECK((GeneratedBody) == (GoldBody));
			}
		}
	}
	CHECK((RejectCount) == (20));
	CHECK((FaultCount) == (2));
	CHECK((CountOccurrences(Aggregate, TEXT("class FVariableReferenceHolderScript\n"))) == (1));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FVarReferenceInitParams DefaultParams;
	CHECK(Generator.BuildReferenceInitializationSource(DefaultParams).Contains(TEXT("int Entry()")));
	FVarReferenceInitParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildReferenceInitializationSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildReferenceInitializationSource(ProbeParams).IsEmpty());
	FVarReferenceInitParams InvalidEnum = DefaultParams;
	InvalidEnum.Declaration = static_cast<EVarRefDecl>(3);
	CHECK(Generator.BuildReferenceInitializationSource(InvalidEnum).IsEmpty());
	FVarReferenceInitParams RejectParams = DefaultParams;
	RejectParams.Source = EVarRefSource::Null;
	RejectParams.Declaration = EVarRefDecl::Auto;
	CHECK(Generator.BuildReferenceInitializationSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (1));

	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-VAR-REFERENCE-INIT-"))) == (150));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (20));
	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/VarReferenceInitGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\VarReferenceInitGenerator.as"))));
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
		TEXT("C:/no-such-root/VarReferenceInitGenerator.as"),
		Dump,
		ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("VarReferenceInitGenerator.as")),
		Dump,
		FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

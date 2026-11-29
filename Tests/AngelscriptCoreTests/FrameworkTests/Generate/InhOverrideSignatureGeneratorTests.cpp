#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestInhOverrideSignatureGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-INH-OVERRIDE-SIGNATURE-PARAMETER_TYPE-EXACT-BASE");

	static int32 IndependentExpected(const TCHAR* Dimension, const TCHAR* Variant, const TCHAR* View)
	{
		if (FCString::Strcmp(Variant, TEXT("INCOMPATIBLE")) == 0)
		{
			return 0;
		}
		if (FCString::Strcmp(View, TEXT("EXPLICIT_BASE")) == 0)
		{
			return 102;
		}
		if (FCString::Strcmp(View, TEXT("BASE")) == 0)
		{
			return FCString::Strcmp(Variant, TEXT("EXACT")) == 0 ? 203 : 102;
		}
		if (FCString::Strcmp(Variant, TEXT("COMPATIBLE_OVERLOAD")) == 0)
		{
			if (FCString::Strcmp(Dimension, TEXT("PARAMETER_COUNT")) == 0)
			{
				return 205;
			}
			if (FCString::Strcmp(Dimension, TEXT("NAME_HIDING")) == 0)
			{
				return 204;
			}
		}
		return 203;
	}

	static FString IndependentNeedle(const TCHAR* Dimension, const TCHAR* Variant)
	{
		if (FCString::Strcmp(Variant, TEXT("INCOMPATIBLE")) == 0)
		{
			if (FCString::Strcmp(Dimension, TEXT("NAME_HIDING")) == 0)
			{
				return TEXT("ResolveRenamed");
			}
			if (FCString::Strcmp(Dimension, TEXT("RETURN_TYPE")) == 0)
			{
				return TEXT("float Resolve");
			}
			if (FCString::Strcmp(Dimension, TEXT("VISIBILITY")) == 0)
			{
				return TEXT("private ");
			}
			return TEXT("override");
		}
		if (FCString::Strcmp(Variant, TEXT("COMPATIBLE_OVERLOAD")) == 0)
		{
			if (FCString::Strcmp(Dimension, TEXT("PARAMETER_COUNT")) == 0)
			{
				return TEXT("Resolve(1, 2)");
			}
			if (FCString::Strcmp(Dimension, TEXT("NAME_HIDING")) == 0)
			{
				return TEXT("Resolve(2.5f)");
			}
			if (FCString::Strcmp(Dimension, TEXT("RETURN_TYPE")) == 0)
			{
				return TEXT("202.0f + float(Value)");
			}
			if (FCString::Strcmp(Dimension, TEXT("CONSTNESS")) == 0)
			{
				return TEXT("int Resolve(int Value)");
			}
			return TEXT("Resolve(1.5f)");
		}
		return TEXT("101 + Value");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kDimensions[] = {
			TEXT("PARAMETER_TYPE"), TEXT("PARAMETER_COUNT"), TEXT("RETURN_TYPE"),
			TEXT("CONSTNESS"), TEXT("VISIBILITY"), TEXT("NAME_HIDING")};
		static const TCHAR* const kVariants[] = {TEXT("EXACT"), TEXT("COMPATIBLE_OVERLOAD"), TEXT("INCOMPATIBLE")};
		static const TCHAR* const kViews[] = {TEXT("BASE"), TEXT("DERIVED"), TEXT("EXPLICIT_BASE")};
		TArray<FExpectedCell> Cells;
		Cells.SetNum(54);
		for (int32 Index = 0; Index < 54; ++Index)
		{
			const TCHAR* const Dimension = kDimensions[Index / 9];
			const TCHAR* const Variant = kVariants[(Index / 3) % 3];
			const TCHAR* const View = kViews[Index % 3];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(
				TEXT("LANG-INH-OVERRIDE-SIGNATURE-%s-%s-%s"),
				Dimension,
				Variant,
				View);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = FCString::Strcmp(Variant, TEXT("INCOMPATIBLE")) == 0;
			Cell.Expected = IndependentExpected(Dimension, Variant, View);
			Cell.Needle = IndependentNeedle(Dimension, Variant);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.InhOverrideSignatureGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][InhOverrideSignatureGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EInhOverrideSignatureDimension;
	using AngelscriptTest::Generate::EInhOverrideSignatureVariant;
	using AngelscriptTest::Generate::EInhOverrideSignatureView;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FInhOverrideSignatureGenerator;
	using AngelscriptTest::Generate::FInhOverrideSignatureParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FInhOverrideSignatureGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-INH-OVERRIDE-SIGNATURE"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangInhOverrideSignatureParameterTypeExactBase"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("InhOverrideSignatureGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(LogTemp, Display, TEXT("InhOverrideSignatureGenerator dump path=%s cases=54 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (36));
	REQUIRE((Cases.Num()) == (54));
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
	CHECK((RejectCount) == (18));

	CHECK((Generator.BuildCaseSource(ProbeCaseId)) == (Generator.BuildCaseSource(ProbeCaseId)));
	CHECK((RepeatAggregate) == (Aggregate));
	CHECK(Aggregate.Contains(TEXT("int EntryLangInhOverrideSignatureParameterTypeExactBase()")));
	CHECK((CountOccurrences(Aggregate, TEXT("class FSignatureBase"))) == (36));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));

	FInhOverrideSignatureParams DefaultParams;
	CHECK(Generator.BuildOverrideSignatureSource(DefaultParams).Contains(TEXT("int Entry()")));
	FInhOverrideSignatureParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildOverrideSignatureSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	CHECK_FALSE(Generator.BuildOverrideSignatureSource(ProbeParams).Contains(TEXT("int Entry()")));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/InhOverrideSignatureGenerator/RepresentativeSources.as"));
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

	FInhOverrideSignatureParams InvalidName = ProbeParams;
	InvalidName.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildOverrideSignatureSource(InvalidName).IsEmpty());
	FInhOverrideSignatureParams InvalidEnum = DefaultParams;
	InvalidEnum.Dimension = static_cast<EInhOverrideSignatureDimension>(6);
	CHECK(Generator.BuildOverrideSignatureSource(InvalidEnum).IsEmpty());
	FInhOverrideSignatureParams RejectParams = DefaultParams;
	RejectParams.Variant = EInhOverrideSignatureVariant::Incompatible;
	CHECK(Generator.BuildOverrideSignatureSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("LANG-INH-ACCESS-DEFAULT-FIELD-OWNER")).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (203));

	{
		INFO(TCHAR_TO_UTF8(*WriteError));
		CHECK(bWroteDump);
	}
	FString ReadBack;
	CHECK(FFileHelper::LoadFileToString(ReadBack, *OutputFile));
	CHECK((ReadBack) == (Dump));
	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-INH-OVERRIDE-SIGNATURE-"))) == (54));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (18));
	CHECK((Generator.BuildDumpSource()) == (Dump));
	CHECK(Dump.EndsWith(TEXT("\n")));
	CHECK_FALSE(Dump.Contains(TEXT("\r")));
	CHECK_FALSE(HasTrailingWhitespace(Dump));

	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/InhOverrideSignatureGenerator.as"), Dump, ProbeError));
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("InhOverrideSignatureGenerator.as")), Dump, FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

#include "TestHarness.h"
#include "Framework/Generate/AngelscriptTestVarAssignTargetGenerator.h"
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

	static constexpr const TCHAR* ProbeCaseId = TEXT("LANG-VAR-ASSIGN-TARGET-SIMPLE-MUTABLE_LOCAL-INT8");
	static constexpr const TCHAR* ZeroCaseId = TEXT("LANG-VAR-ASSIGN-TARGET-SIMPLE-TEMPORARY-SCRIPT_VALUE");
	static constexpr const TCHAR* ForeignCaseId = TEXT("LANG-CF-FOR-CLAUSES-PRESENT-PRESENT-PRESENT-ONE");

	static bool IndependentIsRef(const TCHAR* Type)
	{
		return FCString::Strcmp(Type, TEXT("SCRIPT_REFERENCE")) == 0
			|| FCString::Strcmp(Type, TEXT("NATIVE_REFERENCE")) == 0;
	}

	static bool IndependentIsValueObject(const TCHAR* Type)
	{
		return FCString::Strcmp(Type, TEXT("SCRIPT_VALUE")) == 0
			|| FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0;
	}

	static bool IndependentIsObject(const TCHAR* Type)
	{
		return IndependentIsValueObject(Type) || IndependentIsRef(Type);
	}

	static bool IndependentSupportsCompound(const TCHAR* Type)
	{
		static const TCHAR* const kCompound[] = {
			TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"), TEXT("UINT8"), TEXT("UINT16"),
			TEXT("UINT"), TEXT("UINT64"), TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("TYPEDEF")};
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(kCompound); ++Index)
		{
			if (FCString::Strcmp(Type, kCompound[Index]) == 0)
			{
				return true;
			}
		}
		return false;
	}

	static bool IndependentWritable(const TCHAR* Target)
	{
		return FCString::Strcmp(Target, TEXT("MUTABLE_LOCAL")) == 0
			|| FCString::Strcmp(Target, TEXT("MUTABLE_FIELD")) == 0
			|| FCString::Strcmp(Target, TEXT("REFERENCE_ALIAS")) == 0;
	}

	static bool IndependentForkConstLocalRef(const TCHAR* Assignment, const TCHAR* Target, const TCHAR* Type)
	{
		return IndependentIsRef(Type)
			&& FCString::Strcmp(Target, TEXT("CONST_LOCAL")) == 0
			&& FCString::Strcmp(Assignment, TEXT("COMPOUND")) != 0;
	}

	static bool IndependentForkDiscarded(const TCHAR* Assignment, const TCHAR* Target, const TCHAR* Type)
	{
		const bool bAssign = FCString::Strcmp(Assignment, TEXT("SIMPLE")) == 0
			|| FCString::Strcmp(Assignment, TEXT("COPY_SOURCE")) == 0
			|| FCString::Strcmp(Assignment, TEXT("SELF_ASSIGNMENT")) == 0;
		const bool bTarget = FCString::Strcmp(Target, TEXT("TEMPORARY")) == 0
			|| FCString::Strcmp(Target, TEXT("EXPRESSION_RESULT")) == 0;
		return IndependentIsValueObject(Type) && bAssign && bTarget;
	}

	static bool IndependentReject(const TCHAR* Assignment, const TCHAR* Target, const TCHAR* Type)
	{
		if (IndependentForkConstLocalRef(Assignment, Target, Type)
			|| IndependentForkDiscarded(Assignment, Target, Type))
		{
			return false;
		}
		if (!IndependentWritable(Target))
		{
			return true;
		}
		if (FCString::Strcmp(Assignment, TEXT("COMPOUND")) == 0)
		{
			return !IndependentSupportsCompound(Type);
		}
		if (FCString::Strcmp(Assignment, TEXT("REFERENCE_REBIND")) == 0)
		{
			return !IndependentIsRef(Type);
		}
		return false;
	}

	static int32 IndependentInitial(const TCHAR* Type)
	{
		return FCString::Strcmp(Type, TEXT("BOOL")) == 0 || FCString::Strcmp(Type, TEXT("ENUM")) == 0 ? 0 : 11;
	}

	static int32 IndependentSource(const TCHAR* Type)
	{
		return FCString::Strcmp(Type, TEXT("BOOL")) == 0 || FCString::Strcmp(Type, TEXT("ENUM")) == 0 ? 1 : 29;
	}

	static int32 IndependentAlternate(const TCHAR* Type)
	{
		return FCString::Strcmp(Type, TEXT("BOOL")) == 0 || FCString::Strcmp(Type, TEXT("ENUM")) == 0 ? 0 : 37;
	}

	static int32 IndependentExpected(const TCHAR* Assignment, const TCHAR* Target, const TCHAR* Type)
	{
		if (IndependentForkDiscarded(Assignment, Target, Type))
		{
			return 0;
		}
		if (FCString::Strcmp(Assignment, TEXT("SELF_ASSIGNMENT")) == 0)
		{
			return IndependentInitial(Type);
		}
		if (FCString::Strcmp(Assignment, TEXT("COMPOUND")) == 0)
		{
			return IndependentInitial(Type) + IndependentSource(Type);
		}
		if (FCString::Strcmp(Assignment, TEXT("COPY_SOURCE")) == 0)
		{
			const int32 SourceAfter = FCString::Strcmp(Target, TEXT("REFERENCE_ALIAS")) == 0
				? IndependentSource(Type)
				: (IndependentIsObject(Type) ? IndependentAlternate(Type) : IndependentSource(Type));
			const int32 TargetAfter = IndependentIsRef(Type) ? SourceAfter : IndependentSource(Type);
			return TargetAfter * 100 + SourceAfter;
		}
		if (FCString::Strcmp(Assignment, TEXT("REFERENCE_REBIND")) == 0)
		{
			const int32 SharedAfter = IndependentAlternate(Type);
			return SharedAfter * 100 + SharedAfter;
		}
		return IndependentSource(Type);
	}

	static const TCHAR* IndependentScriptType(const TCHAR* Type)
	{
		if (FCString::Strcmp(Type, TEXT("INT8")) == 0) { return TEXT("int8"); }
		if (FCString::Strcmp(Type, TEXT("INT16")) == 0) { return TEXT("int16"); }
		if (FCString::Strcmp(Type, TEXT("INT")) == 0) { return TEXT("int"); }
		if (FCString::Strcmp(Type, TEXT("INT64")) == 0) { return TEXT("int64"); }
		if (FCString::Strcmp(Type, TEXT("UINT8")) == 0) { return TEXT("uint8"); }
		if (FCString::Strcmp(Type, TEXT("UINT16")) == 0) { return TEXT("uint16"); }
		if (FCString::Strcmp(Type, TEXT("UINT")) == 0) { return TEXT("uint"); }
		if (FCString::Strcmp(Type, TEXT("UINT64")) == 0) { return TEXT("uint64"); }
		if (FCString::Strcmp(Type, TEXT("FLOAT32")) == 0) { return TEXT("float"); }
		if (FCString::Strcmp(Type, TEXT("FLOAT64")) == 0) { return TEXT("double"); }
		if (FCString::Strcmp(Type, TEXT("BOOL")) == 0) { return TEXT("bool"); }
		if (FCString::Strcmp(Type, TEXT("ENUM")) == 0) { return TEXT("ENativeAssignmentEnum"); }
		if (FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0) { return TEXT("NativeCaseAlias"); }
		if (FCString::Strcmp(Type, TEXT("SCRIPT_VALUE")) == 0) { return TEXT("FScriptCaseValue"); }
		if (FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0) { return TEXT("FNativeCaseValue"); }
		if (FCString::Strcmp(Type, TEXT("SCRIPT_REFERENCE")) == 0) { return TEXT("FScriptCaseReference"); }
		return TEXT("FNativeCaseReference");
	}

	static const TCHAR* IndependentTypeSuffix(const TCHAR* Type)
	{
		if (FCString::Strcmp(Type, TEXT("INT8")) == 0) { return TEXT("Int8"); }
		if (FCString::Strcmp(Type, TEXT("INT16")) == 0) { return TEXT("Int16"); }
		if (FCString::Strcmp(Type, TEXT("INT")) == 0) { return TEXT("Int"); }
		if (FCString::Strcmp(Type, TEXT("INT64")) == 0) { return TEXT("Int64"); }
		if (FCString::Strcmp(Type, TEXT("UINT8")) == 0) { return TEXT("Uint8"); }
		if (FCString::Strcmp(Type, TEXT("UINT16")) == 0) { return TEXT("Uint16"); }
		if (FCString::Strcmp(Type, TEXT("UINT")) == 0) { return TEXT("Uint"); }
		if (FCString::Strcmp(Type, TEXT("UINT64")) == 0) { return TEXT("Uint64"); }
		if (FCString::Strcmp(Type, TEXT("FLOAT32")) == 0) { return TEXT("Float32"); }
		if (FCString::Strcmp(Type, TEXT("FLOAT64")) == 0) { return TEXT("Float64"); }
		if (FCString::Strcmp(Type, TEXT("BOOL")) == 0) { return TEXT("Bool"); }
		if (FCString::Strcmp(Type, TEXT("ENUM")) == 0) { return TEXT("Enum"); }
		if (FCString::Strcmp(Type, TEXT("TYPEDEF")) == 0) { return TEXT("Typedef"); }
		if (FCString::Strcmp(Type, TEXT("SCRIPT_VALUE")) == 0) { return TEXT("ScriptValue"); }
		if (FCString::Strcmp(Type, TEXT("NATIVE_VALUE")) == 0) { return TEXT("NativeValue"); }
		if (FCString::Strcmp(Type, TEXT("SCRIPT_REFERENCE")) == 0) { return TEXT("ScriptReference"); }
		return TEXT("NativeReference");
	}

	static const TCHAR* IndependentKindSuffix(const TCHAR* Assignment)
	{
		if (FCString::Strcmp(Assignment, TEXT("COPY_SOURCE")) == 0) { return TEXT("CopySource"); }
		if (FCString::Strcmp(Assignment, TEXT("SELF_ASSIGNMENT")) == 0) { return TEXT("SelfAssignment"); }
		if (FCString::Strcmp(Assignment, TEXT("COMPOUND")) == 0) { return TEXT("Compound"); }
		if (FCString::Strcmp(Assignment, TEXT("REFERENCE_REBIND")) == 0) { return TEXT("ReferenceRebind"); }
		return TEXT("Simple");
	}

	static FString IndependentTypedValue(const TCHAR* Type, const int32 Value)
	{
		if (FCString::Strcmp(Type, TEXT("BOOL")) == 0)
		{
			return Value == 0 ? FString(TEXT("false")) : FString(TEXT("true"));
		}
		if (FCString::Strcmp(Type, TEXT("ENUM")) == 0)
		{
			return Value == 0 ? FString(TEXT("ENativeAssignmentEnum::Zero")) : FString(TEXT("ENativeAssignmentEnum::One"));
		}
		if (FCString::Strcmp(Type, TEXT("SCRIPT_REFERENCE")) == 0)
		{
			return FString::Printf(TEXT("FScriptCaseReference(%d)"), Value);
		}
		if (FCString::Strcmp(Type, TEXT("NATIVE_REFERENCE")) == 0)
		{
			return FString::Printf(TEXT("CreateNativeCaseReference(%d)"), Value);
		}
		return FString::Printf(TEXT("%s(%d)"), IndependentScriptType(Type), Value);
	}

	static FString IndependentNeedle(const TCHAR* Assignment, const TCHAR* Target, const TCHAR* Type)
	{
		if (IndependentForkDiscarded(Assignment, Target, Type))
		{
			return TEXT("return 0;");
		}
		if (FCString::Strcmp(Target, TEXT("REFERENCE_ALIAS")) == 0)
		{
			return FString::Printf(
				TEXT("ApplyAssignmentAlias%s%s("),
				IndependentKindSuffix(Assignment),
				IndependentTypeSuffix(Type));
		}
		if (IndependentReject(Assignment, Target, Type))
		{
			if (FCString::Strcmp(Target, TEXT("CONST_FIELD")) == 0)
			{
				return FString::Printf(TEXT("const FAssignmentHolder%s Holder"), IndependentTypeSuffix(Type));
			}
			if (FCString::Strcmp(Target, TEXT("CONST_LOCAL")) == 0)
			{
				return FString::Printf(TEXT("const %s Target"), IndependentScriptType(Type));
			}
			if (FCString::Strcmp(Target, TEXT("EXPRESSION_RESULT")) == 0)
			{
				return TEXT("(true ?");
			}
			if (FCString::Strcmp(Assignment, TEXT("REFERENCE_REBIND")) == 0)
			{
				return IndependentIsRef(Type) ? TEXT(" = Source;") : TEXT(" = nullptr;");
			}
			if (FCString::Strcmp(Assignment, TEXT("COMPOUND")) == 0)
			{
				return FString::Printf(TEXT(" += %s;"), *IndependentTypedValue(Type, IndependentSource(Type)));
			}
			return TEXT("return 0;");
		}
		if (FCString::Strcmp(Assignment, TEXT("SELF_ASSIGNMENT")) == 0
			&& FCString::Strcmp(Target, TEXT("MUTABLE_LOCAL")) == 0)
		{
			return TEXT("Target = Target;");
		}
		if (FCString::Strcmp(Assignment, TEXT("COMPOUND")) == 0
			&& FCString::Strcmp(Target, TEXT("MUTABLE_FIELD")) == 0)
		{
			return FString::Printf(
				TEXT("Holder.Target += %s;"),
				*IndependentTypedValue(Type, IndependentSource(Type)));
		}
		if (FCString::Strcmp(Assignment, TEXT("COPY_SOURCE")) == 0
			|| FCString::Strcmp(Assignment, TEXT("REFERENCE_REBIND")) == 0)
		{
			return TEXT("* 100 + ObserveAssignmentValue(Source)");
		}
		if (FCString::Strcmp(Target, TEXT("CONST_LOCAL")) == 0)
		{
			return FString::Printf(TEXT("const %s Target"), IndependentScriptType(Type));
		}
		if (FCString::Strcmp(Assignment, TEXT("SIMPLE")) == 0
			&& FCString::Strcmp(Target, TEXT("MUTABLE_LOCAL")) == 0
			&& FCString::Strcmp(Type, TEXT("INT8")) == 0)
		{
			return TEXT("Target = int8(29);");
		}
		return TEXT("return ObserveAssignmentValue(");
	}

	static TArray<FExpectedCell> BuildExpectedCells()
	{
		static const TCHAR* const kAssignments[] = {
			TEXT("SIMPLE"), TEXT("COPY_SOURCE"), TEXT("SELF_ASSIGNMENT"), TEXT("COMPOUND"), TEXT("REFERENCE_REBIND")};
		static const TCHAR* const kTargets[] = {
			TEXT("MUTABLE_LOCAL"), TEXT("CONST_LOCAL"), TEXT("MUTABLE_FIELD"), TEXT("CONST_FIELD"),
			TEXT("REFERENCE_ALIAS"), TEXT("TEMPORARY"), TEXT("EXPRESSION_RESULT")};
		static const TCHAR* const kTypes[] = {
			TEXT("INT8"), TEXT("INT16"), TEXT("INT"), TEXT("INT64"), TEXT("UINT8"), TEXT("UINT16"),
			TEXT("UINT"), TEXT("UINT64"), TEXT("FLOAT32"), TEXT("FLOAT64"), TEXT("BOOL"), TEXT("ENUM"),
			TEXT("TYPEDEF"), TEXT("SCRIPT_VALUE"), TEXT("NATIVE_VALUE"), TEXT("SCRIPT_REFERENCE"),
			TEXT("NATIVE_REFERENCE")};

		TArray<FExpectedCell> Cells;
		Cells.SetNum(595);
		for (int32 Index = 0; Index < 595; ++Index)
		{
			const TCHAR* const Assignment = kAssignments[Index / 119];
			const TCHAR* const Target = kTargets[(Index / 17) % 7];
			const TCHAR* const Type = kTypes[Index % 17];
			FExpectedCell& Cell = Cells[Index];
			Cell.CaseId = FString::Printf(TEXT("LANG-VAR-ASSIGN-TARGET-%s-%s-%s"), Assignment, Target, Type);
			Cell.EntryName = AngelscriptTest::Generate::MakeCanonicalEntryName(Cell.CaseId);
			Cell.bReject = IndependentReject(Assignment, Target, Type);
			Cell.Expected = Cell.bReject ? 0 : IndependentExpected(Assignment, Target, Type);
			Cell.Needle = IndependentNeedle(Assignment, Target, Type);
		}
		return Cells;
	}

	
}

TEST_CASE("AngelscriptCore.FrameworkTests.Generate.VarAssignTargetGenerator.GeneratesAndExportsAllCases", "[FrameworkTests][Generate][VarAssignTargetGenerator]")
{
	using AngelscriptTest::Generate::EGeneratedCaseExecution;
	using AngelscriptTest::Generate::EGeneratedCaseOutcome;
	using AngelscriptTest::Generate::EVarAssignKind;
	using AngelscriptTest::Generate::EVarAssignTarget;
	using AngelscriptTest::Generate::EVarAssignType;
	using AngelscriptTest::Generate::FGeneratedCaseInfo;
	using AngelscriptTest::Generate::FVarAssignTargetGenerator;
	using AngelscriptTest::Generate::FVarAssignTargetParams;
	using AngelscriptTest::Generate::MakeCanonicalEntryName;
	using AngelscriptTest::Generate::TestSupport::CountOccurrences;
	using AngelscriptTest::Generate::TestSupport::ExtractFunction;
	using AngelscriptTest::Generate::TestSupport::HasTrailingWhitespace;
	using AngelscriptTest::Generate::TestSupport::LoadGold;

	const TArray<FExpectedCell> ExpectedCells = BuildExpectedCells();
	FVarAssignTargetGenerator Generator;
	CHECK((FString(Generator.GetProductId())) == (FString(TEXT("LANG-VAR-ASSIGN-TARGET"))));
	CHECK((MakeCanonicalEntryName(ProbeCaseId)) == (FString(TEXT("EntryLangVarAssignTargetSimpleMutableLocalInt8"))));

	int32 CaseCount = 0;
	const FString Aggregate = Generator.BuildAllSource(CaseCount);
	const FString RepeatAggregate = Generator.BuildAllSource(CaseCount);
	const FString Dump = Generator.BuildDumpSource();
	const FString OutputFile =
		AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("VarAssignTargetGenerator"));
	FString WriteError;
	const bool bWroteDump = AngelscriptTest::FGeneratedCaseExport::WriteDump(OutputFile, Dump, WriteError);
	UE_LOG(
		LogTemp,
		Display,
		TEXT("VarAssignTargetGenerator dump path=%s cases=595 wrote=%s error=%s"),
		*OutputFile,
		bWroteDump ? TEXT("true") : TEXT("false"),
		*WriteError);

	TArray<FGeneratedCaseInfo> Cases = Generator.ListCases();
	const TArray<FString> RejectIds = Generator.ListRejectCaseIds();
	CHECK((CaseCount) == (212));
	REQUIRE((Cases.Num()) == (595));
	REQUIRE((RejectIds.Num()) == (383));
	CHECK((RepeatAggregate) == (Aggregate));

	const FString Representative =
		LoadGold(TEXT("LanguageGenerators/VarAssignTargetGenerator/RepresentativeSources.as"));
	CHECK(Representative.Len() > 0);

	int32 RejectCount = 0;
	int32 ZeroCount = 0;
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
		else
		{
			CHECK((Cases[Index].EntryDeclaration) == (FString::Printf(TEXT("int %s()"), *Expected.EntryName)));
			CHECK(Cases[Index].Outcome == EGeneratedCaseOutcome::ReturnValue);
			CHECK(Cases[Index].Execution == EGeneratedCaseExecution::Standalone);
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (Expected.Expected));
			CHECK((Generator.GetExpected(Expected.CaseId)) == (Expected.Expected));
			CHECK(Generator.BuildRejectSource(Expected.CaseId).IsEmpty());
			if (Expected.Expected == 0)
			{
				++ZeroCount;
			}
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
	CHECK((RejectCount) == (383));
	CHECK(ZeroCount > 0);

	const FString OwnedCase = Generator.BuildCaseSource(ProbeCaseId);
	const FString OwnedAgain = Generator.BuildCaseSource(ProbeCaseId);
	CHECK(OwnedCase.Len() > 0);
	CHECK((OwnedAgain) == (OwnedCase));
	CHECK(OwnedCase.Contains(TEXT("int EntryLangVarAssignTargetSimpleMutableLocalInt8()")));
	CHECK(Aggregate.Contains(TEXT("int EntryLangVarAssignTargetSimpleMutableLocalInt8()")));
	CHECK_FALSE(Aggregate.Contains(TEXT("int Entry_")));
	CHECK((CountOccurrences(Aggregate, TEXT("enum ENativeAssignmentEnum\n"))) == (1));
	CHECK((CountOccurrences(Aggregate, TEXT("class FAssignmentHolderInt8\n"))) == (1));

	FVarAssignTargetParams DefaultParams;
	const FString DefaultSingle = Generator.BuildAssignmentSource(DefaultParams);
	CHECK(DefaultSingle.Contains(TEXT("int Entry()")));
	CHECK_FALSE(DefaultSingle.Contains(TEXT("int EntryLang")));
	FVarAssignTargetParams ProbeParams = DefaultParams;
	ProbeParams.FunctionName = TEXT("ProbeEntry");
	CHECK(Generator.BuildAssignmentSource(ProbeParams).Contains(TEXT("int ProbeEntry()")));
	ProbeParams.FunctionName = TEXT("bad-name");
	CHECK(Generator.BuildAssignmentSource(ProbeParams).IsEmpty());
	FVarAssignTargetParams InvalidEnum = DefaultParams;
	InvalidEnum.Assignment = static_cast<EVarAssignKind>(5);
	CHECK(Generator.BuildAssignmentSource(InvalidEnum).IsEmpty());
	FVarAssignTargetParams RejectParams = DefaultParams;
	RejectParams.Target = EVarAssignTarget::ConstField;
	CHECK(Generator.BuildAssignmentSource(RejectParams).IsEmpty());
	CHECK(Generator.BuildCaseSource(TEXT("UNKNOWN-CASE")).IsEmpty());
	CHECK(Generator.BuildCaseSource(ForeignCaseId).IsEmpty());
	CHECK((Generator.GetExpected(TEXT("UNKNOWN-CASE"))) == (0));
	CHECK((Generator.GetExpected(ZeroCaseId)) == (0));
	bool bFoundZeroCase = false;
	for (int32 Index = 0; Index < Cases.Num(); ++Index)
	{
		if (Cases[Index].CaseId == ZeroCaseId)
		{
			bFoundZeroCase = true;
			CHECK(Cases[Index].ExpectedReturn.IsSet());
			CHECK((Cases[Index].ExpectedReturn.Get(MIN_int32)) == (0));
		}
	}
	CHECK(bFoundZeroCase);

	TArray<FGeneratedCaseInfo> Retained = Generator.ListCases();
	Retained[0].CaseId = TEXT("MUTATED");
	Retained[0].ExpectedReturn.Reset();
	const TArray<FGeneratedCaseInfo> Relisted = Generator.ListCases();
	CHECK((Relisted[0].CaseId) == (ExpectedCells[0].CaseId));
	CHECK(Relisted[0].ExpectedReturn.IsSet());
	CHECK((Relisted[0].ExpectedReturn.Get(MIN_int32)) == (ExpectedCells[0].Expected));

	CHECK((CountOccurrences(Dump, TEXT("// Case: LANG-VAR-ASSIGN-TARGET-"))) == (595));
	CHECK((CountOccurrences(Dump, TEXT("// Reject module"))) == (383));
	CHECK((OutputFile.EndsWith(TEXT("GeneratedCases/VarAssignTargetGenerator.as"))
		|| OutputFile.EndsWith(TEXT("GeneratedCases\\VarAssignTargetGenerator.as"))));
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

	CHECK(AngelscriptTest::FGeneratedCaseExport::ResolveOutputFile(TEXT("")).IsEmpty());
	const FString Sibling = FPaths::Combine(FPaths::GetPath(OutputFile), TEXT("SiblingProbe.as"));
	FFileHelper::SaveStringToFile(TEXT("keep\n"), *Sibling, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString ProbeError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		TEXT("C:/no-such-root/VarAssignTargetGenerator.as"),
		Dump,
		ProbeError));
	CHECK(ProbeError.Len() > 0);
	const FString BlockingFile = OutputFile + TEXT(".block");
	FFileHelper::SaveStringToFile(TEXT("file\n"), *BlockingFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FString FileParentError;
	CHECK_FALSE(AngelscriptTest::FGeneratedCaseExport::WriteDump(
		FPaths::Combine(BlockingFile, TEXT("VarAssignTargetGenerator.as")),
		Dump,
		FileParentError));
	FString SiblingRead;
	CHECK(FFileHelper::LoadFileToString(SiblingRead, *Sibling));
	CHECK((SiblingRead) == (FString(TEXT("keep\n"))));
	IFileManager::Get().Delete(*Sibling);
	IFileManager::Get().Delete(*BlockingFile);
}

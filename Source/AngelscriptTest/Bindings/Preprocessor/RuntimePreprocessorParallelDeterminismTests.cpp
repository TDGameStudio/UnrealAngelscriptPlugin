#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptThreadingPolicy.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "frontend/Unreal/AngelscriptUnrealPreprocessor.h"

namespace AngelscriptParallelPreprocessTest_Private
{
	struct FPreprocessCapture
	{
		bool bSucceeded = false;
		bool bUsedParallel = false;
		TArray<FString> Diagnostics;
		TArray<FName> InternedNames;
		TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
	};

	static FPreprocessCapture RunBatch(
		const TArray<TPair<FString, FString>>& Files,
		const TOptional<FAngelscriptThreadingOptions>& ThreadingOverride)
	{
		FPreprocessCapture Out;
		TMap<FName, int32> NameToIndex;

		FAngelscriptPreprocessorContext Ctx;
		Ctx.bDefaultFunctionBlueprintCallable = true;
		Ctx.bScriptFloatIsFloat64 = true;
		Ctx.ThreadingOptions = ThreadingOverride;
		Ctx.ClassLookup = [](const FString&, TSharedPtr<FAngelscriptModuleDesc>*)
		{
			return TSharedPtr<FAngelscriptClassDesc>();
		};
		Ctx.DiagnosticSink = [&Out](const FString& Filename, const FAngelscriptEngine::FDiagnostic& Diag)
		{
			Out.Diagnostics.Add(FString::Printf(
				TEXT("%s|%d|%d|%s"),
				*Filename,
				Diag.Row,
				Diag.bIsError ? 1 : 0,
				*Diag.Message));
		};
		Ctx.StaticNameInterner = [&Out, &NameToIndex](const FName& Name) -> int32
		{
			if (const int32* Existing = NameToIndex.Find(Name))
			{
				return *Existing;
			}
			const int32 NewIdx = Out.InternedNames.Num();
			Out.InternedNames.Add(Name);
			NameToIndex.Add(Name, NewIdx);
			return NewIdx;
		};

		FAngelscriptPreprocessor Preprocessor(Ctx);
		for (const TPair<FString, FString>& Entry : Files)
		{
			const FString VPath = Entry.Key.StartsWith(TEXT("/")) ? Entry.Key : (TEXT("/Angelscript/Memory/ParallelPreprocess/") + Entry.Key);
			Preprocessor.AddSource(FAngelscriptSource::FromMemorySource(VPath, Entry.Value), false);
		}
		Out.bSucceeded = Preprocessor.Preprocess();
		Out.bUsedParallel = Preprocessor.DidLastPreprocessUseParallel();
		Out.Modules = Preprocessor.GetModulesToCompile();
		return Out;
	}

	static TArray<TPair<FString, FString>> MakeDiverseValidBatch()
	{
		TArray<TPair<FString, FString>> Batch;
		Batch.Emplace(TEXT("ParBase.as"), TEXT(
			"UENUM()\n"
			"enum EParMode { Alpha = 0, Beta = 1 }\n\n"
			"USTRUCT()\n"
			"struct FParPayload\n"
			"{\n"
			"\tUPROPERTY()\n"
			"\tint Value = 10;\n"
			"\tUPROPERTY()\n"
			"\tFName Tag = FName(\"BaseTag\");\n"
			"}\n\n"
			"UCLASS()\n"
			"class UParBase : UObject\n"
			"{\n"
			"\tUPROPERTY()\n"
			"\tint BaseCount = 1;\n\n"
			"\tUFUNCTION(BlueprintEvent)\n"
			"\tint OnBaseIntEvent(int X) { return X + 1; }\n\n"
			"\tUFUNCTION(BlueprintEvent)\n"
			"\tfloat OnBaseFloatEvent(float V) { return V + 1.5; }\n"
			"}\n"));

		for (int32 i = 0; i < 11; ++i)
		{
			const FString Code = FString::Printf(TEXT(
				"UFUNCTION()\n"
				"int ParGlobalFn_%02d(int X)\n"
				"{\n"
				"\tFName LocalTag = FName(\"GlobalName_%02d\");\n"
				"\tFString Msg = FString::Format(\"Val={}\", X);\n"
				"\treturn X + %d;\n"
				"}\n\n"
				"UCLASS()\n"
				"class UParChild_%02d : UParBase\n"
				"{\n"
				"\tUPROPERTY()\n"
				"\tint ChildVal_%02d = %d;\n\n"
				"\tdefault BaseCount = %d;\n\n"
				"\tUFUNCTION(BlueprintEvent)\n"
				"\tbool OnChildBoolEvent_%02d(int A) { return A > %d; }\n\n"
				"\tUFUNCTION()\n"
				"\tint SumLoop(const TArray<int>& Items)\n"
				"\t{\n"
				"\t\tint Acc = 0;\n"
				"\t\tfor (int Item : Items) { Acc += Item; }\n"
				"\t\tFName Tag = FName(\"ChildTag_%02d\");\n"
				"\t\treturn Acc + ChildVal_%02d;\n"
				"\t}\n"
				"}\n"),
				i, i, i + 1, i, i, i * 2, i + 5, i, i, i, i);
			Batch.Emplace(FString::Printf(TEXT("ParChild_%02d.as"), i), Code);
		}
		return Batch;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptPreprocessorParallelDeterminismTest,
	"Angelscript.UnitTest.Bindings.Preprocessor.ParallelDeterminismParity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptPreprocessorParallelDeterminismTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptParallelPreprocessTest_Private;

	const TArray<TPair<FString, FString>> Batch = MakeDiverseValidBatch();
	const FPreprocessCapture Serial = RunBatch(Batch, FAngelscriptThreadingOptions::ForceSingleThreaded());
	if (!TestTrue(TEXT("Serial preprocess succeeded"), Serial.bSucceeded))
	{
		return false;
	}
	TestFalse(TEXT("ForceSingleThreaded stayed serial"), Serial.bUsedParallel);
	TestTrue(TEXT("Serial produced 0 diagnostics"), Serial.Diagnostics.IsEmpty());
	TestEqual(TEXT("Serial produced 12 modules"), Serial.Modules.Num(), Batch.Num());
	TestTrue(TEXT("Serial interned static names"), Serial.InternedNames.Num() > 0);

	FAngelscriptThreadingOptions ParallelOpt;
	ParallelOpt.bEnableThreading = true;
	ParallelOpt.bParallelPreprocess = true;

	for (int32 Iter = 0; Iter < 5; ++Iter)
	{
		const FPreprocessCapture Parallel = RunBatch(Batch, ParallelOpt);
		if (!TestTrue(FString::Printf(TEXT("Parallel iter %d succeeded"), Iter), Parallel.bSucceeded))
		{
			return false;
		}
		if (!FAngelscriptThreadingPolicy::IsCommandLineSingleThreaded())
		{
			TestTrue(FString::Printf(TEXT("Parallel iter %d used ParallelFor"), Iter), Parallel.bUsedParallel);
		}
		TestEqual(TEXT("Diagnostics count matches"), Parallel.Diagnostics.Num(), Serial.Diagnostics.Num());
		TestEqual(TEXT("Interned StaticNames count matches"), Parallel.InternedNames.Num(), Serial.InternedNames.Num());
		for (int32 NameIdx = 0; NameIdx < FMath::Min(Parallel.InternedNames.Num(), Serial.InternedNames.Num()); ++NameIdx)
		{
			TestEqual(
				FString::Printf(TEXT("Iter %d StaticName[%d] matches"), Iter, NameIdx),
				Parallel.InternedNames[NameIdx],
				Serial.InternedNames[NameIdx]);
		}

		if (!TestEqual(TEXT("Module count matches"), Parallel.Modules.Num(), Serial.Modules.Num()))
		{
			return false;
		}
		for (int32 ModIdx = 0; ModIdx < Serial.Modules.Num(); ++ModIdx)
		{
			const FAngelscriptModuleDesc& S = *Serial.Modules[ModIdx];
			const FAngelscriptModuleDesc& P = *Parallel.Modules[ModIdx];
			TestEqual(TEXT("ModuleName matches"), P.ModuleName, S.ModuleName);
			TestEqual(TEXT("Module CodeHash matches"), P.CodeHash, S.CodeHash);
			TestEqual(TEXT("Module Classes count matches"), P.Classes.Num(), S.Classes.Num());
			TestEqual(TEXT("Module Enums count matches"), P.Enums.Num(), S.Enums.Num());
			TestEqual(TEXT("Module Code section count matches"), P.Code.Num(), S.Code.Num());

			for (int32 ClassIdx = 0; ClassIdx < FMath::Min(P.Classes.Num(), S.Classes.Num()); ++ClassIdx)
			{
				const FAngelscriptClassDesc& SC = *S.Classes[ClassIdx];
				const FAngelscriptClassDesc& PC = *P.Classes[ClassIdx];
				TestEqual(TEXT("ClassName matches"), PC.ClassName, SC.ClassName);
				TestEqual(TEXT("Class SuperClass matches"), PC.SuperClass, SC.SuperClass);
				TestEqual(TEXT("Class Properties count matches"), PC.Properties.Num(), SC.Properties.Num());
				TestEqual(TEXT("Class Methods count matches"), PC.Methods.Num(), SC.Methods.Num());
			}
			for (int32 SecIdx = 0; SecIdx < FMath::Min(P.Code.Num(), S.Code.Num()); ++SecIdx)
			{
				const FAngelscriptModuleDesc::FCodeSection& SS = S.Code[SecIdx];
				const FAngelscriptModuleDesc::FCodeSection& PS = P.Code[SecIdx];
				TestEqual(TEXT("ProcessedCode bit-for-bit matches"), PS.Code, SS.Code);
				TestEqual(TEXT("Section CodeHash matches"), PS.CodeHash, SS.CodeHash);
				TestEqual(TEXT("Section SourceTextHash matches"), PS.SourceTextHash, SS.SourceTextHash);
				TestEqual(TEXT("SourceProvenance count matches"), PS.SourceProvenance.Num(), SS.SourceProvenance.Num());
				for (int32 ProvIdx = 0; ProvIdx < FMath::Min(PS.SourceProvenance.Num(), SS.SourceProvenance.Num()); ++ProvIdx)
				{
					TestEqual(TEXT("Provenance Offset"), PS.SourceProvenance[ProvIdx].ProcessedCodeUnitOffset, SS.SourceProvenance[ProvIdx].ProcessedCodeUnitOffset);
					TestEqual(TEXT("Provenance Length"), PS.SourceProvenance[ProvIdx].ProcessedCodeUnitLength, SS.SourceProvenance[ProvIdx].ProcessedCodeUnitLength);
					TestEqual(TEXT("Provenance Generator"), PS.SourceProvenance[ProvIdx].GeneratorName, SS.SourceProvenance[ProvIdx].GeneratorName);
				}
			}
		}
	}

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptPreprocessorParallelErrorIsolationTest,
	"Angelscript.UnitTest.Bindings.Preprocessor.ParallelErrorAndIsolationDeterminism",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptPreprocessorParallelErrorIsolationTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptParallelPreprocessTest_Private;

	FAngelscriptThreadingOptions ParallelOpt;
	ParallelOpt.bEnableThreading = true;
	ParallelOpt.bParallelPreprocess = true;

	// Batch 1: Multi-file macro errors + unrelated valid UPROPERTY isolation
	{
		TArray<TPair<FString, FString>> ErrBatch;
		ErrBatch.Emplace(TEXT("Err00_Valid.as"), TEXT(
			"UCLASS()\nclass UErrValid0 : UObject\n{\n\tUPROPERTY()\n\tint GoodProp0 = 1;\n}\n"));
		ErrBatch.Emplace(TEXT("Err01_BadProp.as"), TEXT(
			"UCLASS()\nclass UErrBad1 : UObject\n{\n\tUPROPERTY(TotallyInvalidSpecifierXYZ)\n\tint BadProp = 2;\n}\n"));
		ErrBatch.Emplace(TEXT("Err02_ValidAfterBad.as"), TEXT(
			"UCLASS()\nclass UErrValid2 : UObject\n{\n\tUPROPERTY()\n\tint GoodProp2 = 3;\n}\n"));
		ErrBatch.Emplace(TEXT("Err03_BadGlobalFn.as"), TEXT(
			"UFUNCTION(BlueprintEvent)\nvoid BadGlobalEvent() {}\n"));
		ErrBatch.Emplace(TEXT("Err04_ValidTail.as"), TEXT(
			"UCLASS()\nclass UErrValid4 : UObject\n{\n\tUPROPERTY()\n\tFName Tag = FName(\"TailTag\");\n}\n"));

		const FPreprocessCapture Serial = RunBatch(ErrBatch, FAngelscriptThreadingOptions::ForceSingleThreaded());
		const FPreprocessCapture Parallel = RunBatch(ErrBatch, ParallelOpt);

		TestFalse(TEXT("Serial failed closed on invalid macros"), Serial.bSucceeded);
		TestFalse(TEXT("Parallel failed closed on invalid macros"), Parallel.bSucceeded);
		TestEqual(TEXT("Exact diagnostic count matches"), Parallel.Diagnostics.Num(), Serial.Diagnostics.Num());
		TestTrue(TEXT("At least 2 diagnostics emitted"), Serial.Diagnostics.Num() >= 2);
		for (int32 i = 0; i < FMath::Min(Parallel.Diagnostics.Num(), Serial.Diagnostics.Num()); ++i)
		{
			TestEqual(FString::Printf(TEXT("Diagnostic[%d] matches in FileIndex order"), i), Parallel.Diagnostics[i], Serial.Diagnostics[i]);
		}

		// Verify unrelated valid file Err02_ValidAfterBad still registered GoodProp2 in parallel mode!
		if (TestTrue(TEXT("Err02 module exists"), Parallel.Modules.Num() > 2 && Parallel.Modules[2]->Classes.Num() == 1))
		{
			TestEqual(TEXT("Valid file UPROPERTY not suppressed by sibling error"), Parallel.Modules[2]->Classes[0]->Properties.Num(), 1);
		}
	}

	// Batch 2: Retired literal assets in Stage 5b
	{
		TArray<TPair<FString, FString>> RetiredBatch;
		for (int32 i = 0; i < 6; ++i)
		{
			if (i == 1 || i == 4)
			{
				RetiredBatch.Emplace(FString::Printf(TEXT("Ret_%02d.as"), i), TEXT("asset MyLegacy of UObject {}\n"));
			}
			else
			{
				RetiredBatch.Emplace(FString::Printf(TEXT("Ret_%02d.as"), i), FString::Printf(TEXT("int RetOk_%02d() { return %d; }\n"), i, i));
			}
		}

		const FPreprocessCapture Serial = RunBatch(RetiredBatch, FAngelscriptThreadingOptions::ForceSingleThreaded());
		const FPreprocessCapture Parallel = RunBatch(RetiredBatch, ParallelOpt);

		TestFalse(TEXT("Serial rejected retired literal assets"), Serial.bSucceeded);
		TestFalse(TEXT("Parallel rejected retired literal assets"), Parallel.bSucceeded);
		TestEqual(TEXT("Retired literal diagnostic count matches"), Parallel.Diagnostics.Num(), Serial.Diagnostics.Num());
		for (int32 i = 0; i < FMath::Min(Parallel.Diagnostics.Num(), Serial.Diagnostics.Num()); ++i)
		{
			TestEqual(FString::Printf(TEXT("Retired diagnostic[%d] matches"), i), Parallel.Diagnostics[i], Serial.Diagnostics[i]);
		}
	}

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptPreprocessorParallelThresholdAndPolicyTest,
	"Angelscript.UnitTest.Bindings.Preprocessor.ParallelThresholdAndPolicyControl",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptPreprocessorParallelThresholdAndPolicyTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptParallelPreprocessTest_Private;

	// Below threshold (3 < 4): must remain serial even when parallel is requested.
	TArray<TPair<FString, FString>> SmallBatch;
	for (int32 i = 0; i < 3; ++i)
	{
		SmallBatch.Emplace(FString::Printf(TEXT("Small_%d.as"), i), FString::Printf(TEXT("int SmallFn_%d() { return %d; }\n"), i, i));
	}
	FAngelscriptThreadingOptions ParallelOpt;
	ParallelOpt.bEnableThreading = true;
	ParallelOpt.bParallelPreprocess = true;
	const FPreprocessCapture SmallRes = RunBatch(SmallBatch, ParallelOpt);
	TestTrue(TEXT("Small batch succeeded"), SmallRes.bSucceeded);
	TestFalse(TEXT("Batch below threshold stays serial"), SmallRes.bUsedParallel);

	// CVar as.Compiler.ParallelPreprocess=0 disables parallel preprocess without override.
	IConsoleVariable* ParallelPreprocessCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Compiler.ParallelPreprocess"));
	IConsoleVariable* MasterCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Threading.Enabled"));
	if (!TestNotNull(TEXT("as.Compiler.ParallelPreprocess exists"), ParallelPreprocessCVar)
		|| !TestNotNull(TEXT("as.Threading.Enabled exists"), MasterCVar))
	{
		return false;
	}
	const int32 SavedPP = ParallelPreprocessCVar->GetInt();
	const int32 SavedMaster = MasterCVar->GetInt();
	ON_SCOPE_EXIT
	{
		ParallelPreprocessCVar->Set(SavedPP, ECVF_SetByCode);
		MasterCVar->Set(SavedMaster, ECVF_SetByCode);
	};

	TArray<TPair<FString, FString>> LargeBatch = SmallBatch;
	LargeBatch.Emplace(TEXT("Small_3.as"), TEXT("int SmallFn_3() { return 3; }\n"));

	ParallelPreprocessCVar->Set(0, ECVF_SetByCode);
	const FPreprocessCapture DisabledByStageCVar = RunBatch(LargeBatch, TOptional<FAngelscriptThreadingOptions>());
	TestTrue(TEXT("Stage CVar=0 batch succeeded"), DisabledByStageCVar.bSucceeded);
	TestFalse(TEXT("Stage CVar=0 forces serial"), DisabledByStageCVar.bUsedParallel);

	ParallelPreprocessCVar->Set(1, ECVF_SetByCode);
	MasterCVar->Set(0, ECVF_SetByCode);
	const FPreprocessCapture DisabledByMasterCVar = RunBatch(LargeBatch, TOptional<FAngelscriptThreadingOptions>());
	TestTrue(TEXT("Master CVar=0 batch succeeded"), DisabledByMasterCVar.bSucceeded);
	TestFalse(TEXT("Master CVar=0 forces serial"), DisabledByMasterCVar.bUsedParallel);

	return !HasAnyErrors();
}
#endif

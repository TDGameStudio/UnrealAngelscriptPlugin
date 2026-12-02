#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"

namespace AngelscriptMultithreadedCompilerTest_Private
{
	FString CreateMultiWaveFixtureDirectory(bool bInjectError)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/mt-wave-compile") / Id);
		IFileManager::Get().MakeDirectory(*Root, true);

		// Wave 0: 16 independent base classes
		for (int32 i = 0; i < 16; ++i)
		{
			const FString File = Root / FString::Printf(TEXT("Wave0_Base%02d.as"), i);
			const FString Source = FString::Printf(
				TEXT("UCLASS()\nclass UWave0Base%02d : UObject\n{\n\tUFUNCTION()\n\tint Value() const { return %d; }\n}\n"),
				i, i + 10);
			FFileHelper::SaveStringToFile(Source, *File);
		}

		// Wave 1: 8 derived classes depending on Wave 0
		for (int32 i = 0; i < 8; ++i)
		{
			const FString File = Root / FString::Printf(TEXT("Wave1_Mid%02d.as"), i);
			const FString Source = FString::Printf(
				TEXT("UCLASS()\nclass UWave1Mid%02d : UWave0Base%02d\n{\n\tUFUNCTION()\n\tint MidValue() const { return Value() + %d; }\n}\n"),
				i, i * 2, i + 1);
			FFileHelper::SaveStringToFile(Source, *File);
		}

		// Wave 2: 1 top-level aggregator + 1 large single-module file (32 functions)
		{
			const FString File = Root / TEXT("Wave2_Top.as");
			const FString Source = bInjectError
				? TEXT("UCLASS()\nclass UWave2Top : UWave1Mid03\n{\n\tUFUNCTION()\n\tint Total() const { return UnknownSymbol + 1; }\n}\n")
				: TEXT("UCLASS()\nclass UWave2Top : UWave1Mid03\n{\n\tUFUNCTION()\n\tint Total() const { return MidValue() * 2; }\n}\n");
			FFileHelper::SaveStringToFile(Source, *File);
		}
		{
			FString LargeSource = TEXT("UCLASS()\nclass UWaveLargeModule : UObject\n{\n");
			for (int32 i = 0; i < 32; ++i)
			{
				LargeSource += FString::Printf(TEXT("\tUFUNCTION()\n\tint Fn%02d(int X) const { return X + %d; }\n"), i, i);
			}
			LargeSource += TEXT("}\n");
			FFileHelper::SaveStringToFile(LargeSource, *(Root / TEXT("Wave0_LargeModule.as")));
		}

		return Root;
	}

	int32 InvokeIntFunction(UClass* Class, const TCHAR* FunctionName)
	{
		TStrongObjectPtr<UObject> Obj(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Fn = Obj ? Obj->FindFunction(FunctionName) : nullptr;
		if (!Fn)
		{
			return MIN_int32;
		}
		struct FParams { int32 ReturnValue = MIN_int32; } Params;
		Obj->ProcessEvent(Fn, &Params);
		return Params.ReturnValue;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptMultithreadedWaveCompileParityTest,
	"Angelscript.UnitTest.Compiler.Multithreaded.WaveParityMatchesSingleThreaded",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptMultithreadedWaveCompileParityTest::RunTest(const FString& Parameters)
{
	IConsoleVariable* WorkerCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Compiler.WorkerCount"));
	if (!TestNotNull(TEXT("as.Compiler.WorkerCount CVar exists"), WorkerCVar))
	{
		return false;
	}
	const int32 SavedWorkers = WorkerCVar->GetInt();
	ON_SCOPE_EXIT
	{
		WorkerCVar->Set(SavedWorkers, ECVF_SetByCode);
	};

	const FString Root = AngelscriptMultithreadedCompilerTest_Private::CreateMultiWaveFixtureDirectory(false);
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*Root, false, true);
	};

	auto RunWithWorkers = [&](int32 Workers, int32& OutModules, int32& OutResult) -> bool
	{
		WorkerCVar->Set(Workers, ECVF_SetByCode);
		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/ASWaveMT_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
		Engine.Start(Request);
		if (!Engine.IsReady())
		{
			AddError(FString::Printf(TEXT("Workers=%d failed: %s"), Workers, *Engine.GetDiagnostic()));
			return false;
		}
		OutModules = Engine.GetPublishedModuleCount();
		UClass* TopClass = Engine.FindScriptClass(TEXT("UWave2Top"));
		if (!TopClass)
		{
			AddError(TEXT("UWave2Top was not published."));
			return false;
		}
		OutResult = AngelscriptMultithreadedCompilerTest_Private::InvokeIntFunction(TopClass, TEXT("Total"));
		Engine.Stop();
		return true;
	};

	int32 SingleModules = 0, SingleResult = 0;
	int32 MultiModules = 0, MultiResult = 0;
	if (!RunWithWorkers(1, SingleModules, SingleResult) || !RunWithWorkers(4, MultiModules, MultiResult))
	{
		return false;
	}

	TestEqual(TEXT("Published module count matches (1 vs 4 workers)"), MultiModules, SingleModules);
	TestEqual(TEXT("Expected 26 modules published"), MultiModules, 26);
	TestEqual(TEXT("Top class ProcessEvent result matches (1 vs 4 workers)"), MultiResult, SingleResult);
	TestEqual(TEXT("Expected deterministic result ((6+10)+4)*2 = 40"), MultiResult, 40);

	// Failure diagnostic parity between 1 worker and 4 workers
	const FString ErrorRoot = AngelscriptMultithreadedCompilerTest_Private::CreateMultiWaveFixtureDirectory(true);
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*ErrorRoot, false, true);
	};

	auto RunFailure = [&](int32 Workers) -> FString
	{
		WorkerCVar->Set(Workers, ECVF_SetByCode);
		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.SourceRoots.Add(ErrorRoot);
		Request.ScriptPackageName = TEXT("/Script/ASWaveMTErr_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
		Engine.Start(Request);
		TestEqual(TEXT("Error fixture fails startup"), Engine.GetState(), EAngelscriptEngineState::Failed);
		return Engine.GetDiagnostic();
	};

	const FString SingleErr = RunFailure(1);
	const FString MultiErr = RunFailure(4);
	TestFalse(TEXT("Single-threaded failure has diagnostic"), SingleErr.IsEmpty());
	TestEqual(TEXT("Failure diagnostic matches deterministically (1 vs 4 workers)"), MultiErr, SingleErr);

	return !HasAnyErrors();
}
#endif

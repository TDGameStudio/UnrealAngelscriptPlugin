#include "CoreMinimal.h"
#include "catch2/catch_test_macros.hpp"

#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "Framework/JIT/AngelscriptJITDiffHarness.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "RuntimeJIT/AngelscriptJITConfiguration.h"
#include "RuntimeJIT/AngelscriptJITCoordinator.h"
#include "RuntimeJITMockBackends.h"

#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

namespace RuntimeJITHotReloadTests_Private
{
	struct FScopedJITCVars
	{
		FString OldMode;
		FString OldBackend;
		FString OldPolicy;
		int32 OldThreshold = -1;
		FString OldFilter;
		EAngelscriptJITExecutionMode OldSettingMode;
		TSubclassOf<UAngelscriptRuntimeJITBackend> OldSettingBackend;
		EAngelscriptRuntimeJITCompilePolicy OldSettingPolicy;
		int32 OldSettingThreshold = 16;

		FScopedJITCVars()
		{
			IConsoleManager& CM = IConsoleManager::Get();
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.JIT.Mode")))
			{
				OldMode = V->GetString();
				V->Set(TEXT(""));
			}
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.Backend")))
			{
				OldBackend = V->GetString();
				V->Set(TEXT(""));
			}
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.CompilePolicy")))
			{
				OldPolicy = V->GetString();
				V->Set(TEXT(""));
			}
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.HotThreshold")))
			{
				OldThreshold = V->GetInt();
				V->Set(-1);
			}
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.FunctionFilter")))
			{
				OldFilter = V->GetString();
				V->Set(TEXT(""));
			}

			UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
			OldSettingMode = Settings->JITExecutionMode;
			OldSettingBackend = Settings->RuntimeJITBackendClass;
			OldSettingPolicy = Settings->RuntimeJITCompilePolicy;
			OldSettingThreshold = Settings->RuntimeJITHotThreshold;

			Settings->JITExecutionMode = EAngelscriptJITExecutionMode::Auto;
			Settings->RuntimeJITBackendClass = nullptr;
			Settings->RuntimeJITCompilePolicy = EAngelscriptRuntimeJITCompilePolicy::EagerSync;
			Settings->RuntimeJITHotThreshold = 16;
		}

		~FScopedJITCVars()
		{
			IConsoleManager& CM = IConsoleManager::Get();
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.JIT.Mode")))
			{
				V->Set(*OldMode);
			}
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.Backend")))
			{
				V->Set(*OldBackend);
			}
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.CompilePolicy")))
			{
				V->Set(*OldPolicy);
			}
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.HotThreshold")))
			{
				V->Set(OldThreshold);
			}
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.FunctionFilter")))
			{
				V->Set(*OldFilter);
			}

			UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
			Settings->JITExecutionMode = OldSettingMode;
			Settings->RuntimeJITBackendClass = OldSettingBackend;
			Settings->RuntimeJITCompilePolicy = OldSettingPolicy;
			Settings->RuntimeJITHotThreshold = OldSettingThreshold;
		}
	};

	static FString MakeTempSourceDir(const TCHAR* Subdir)
	{
		const FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests") / Subdir / FGuid::NewGuid().ToString(EGuidFormats::Digits));
		IFileManager::Get().MakeDirectory(*Dir, true);
		return Dir;
	}

	static int32 CallIntArgIntReturn(FAngelscriptEngine& Engine, asIScriptFunction* Fn, int32 Arg)
	{
		REQUIRE(Fn != nullptr);
		FAngelscriptEngineScope Scope(Engine);
		asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
		REQUIRE(ScriptEngine != nullptr);

		asIScriptContext* Ctx = ScriptEngine->CreateContext();
		REQUIRE(Ctx != nullptr);
		ON_SCOPE_EXIT
		{
			Ctx->Release();
		};

		REQUIRE(Ctx->Prepare(Fn) >= 0);
		REQUIRE(Ctx->SetArgDWord(0, static_cast<asDWORD>(Arg)) >= 0);
		REQUIRE(Ctx->Execute() == asEXECUTION_FINISHED);
		return static_cast<int32>(Ctx->GetReturnDWord());
	}

	static FAngelscriptEngineConfig MakeMockARuntimeJITConfig()
	{
		FAngelscriptEngineConfig Config;
		Config.bIgnoreProcessCommandLineForJIT = true;
		Config.JITExecutionModeOverride = EAngelscriptJITExecutionMode::RuntimeOnly;
		FAngelscriptRuntimeJITBackendId MockAId;
		REQUIRE(FAngelscriptRuntimeJITBackendId::TryParse(TEXT("mock-a"), MockAId));
		Config.RuntimeJITBackendOverride = MockAId;
		Config.RuntimeJITCompilePolicyOverride = EAngelscriptRuntimeJITCompilePolicy::EagerSync;
		Config.DebugServerPort = 0;
		return Config;
	}
}

TEST_CASE("AngelscriptRuntimeJIT.HotReload.MultiGenerationRetiresOldBindingAndExecutesNewVersion", "[RuntimeJIT][HotReload]")
{
	using namespace RuntimeJITHotReloadTests_Private;
	using namespace AngelscriptJITDiffHarness;
	FScopedJITCVars Guard;

	auto& CountersA = RuntimeJITMockState::GetCountersA();
	CountersA.Reset(100);

	const FString SourceRoot = MakeTempSourceDir(TEXT("jit-multigen"));
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
	};

	const FString ScriptPath = SourceRoot / TEXT("HotJitModule.as");
	REQUIRE(FFileHelper::SaveStringToFile(
		TEXT("int HotCompute(int X) { return X + 1; }\n"),
		*ScriptPath));

	{
		TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(
			MakeMockARuntimeJITConfig(),
			FAngelscriptEngineDependencies{});
		ON_SCOPE_EXIT
		{
			Engine->Shutdown();
		};

		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = FString::Printf(
			TEXT("/Script/RuntimeJITHotReload_%s"),
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
		Req.bEnableModuleCache = false;
		Req.DebugServerPort = 0;

		Engine->Start(Req);
		INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
		REQUIRE(Engine->IsReady());

		// v1: JIT compiled and executing
		asIScriptFunction* FnV1 = FindFunction(*Engine, "HotJitModule", "HotCompute");
		REQUIRE(FnV1 != nullptr);
		REQUIRE(static_cast<asCScriptFunction*>(FnV1)->HasJITBinding());
		const int32 CompilesAfterV1 = CountersA.CompileCalls.load();
		const int32 ReleasedAfterV1 = CountersA.ReleasedLeases.load();
		CHECK(CompilesAfterV1 >= 1);
		CHECK(CountersA.LiveLeases.load() >= 1);

		CHECK(CallIntArgIntReturn(*Engine, FnV1, 5) == 105);
		CHECK(CountersA.ExecuteCalls.load() == 1);

		// v2: soft reload must retire v1 JIT binding and compile v2
		CountersA.ReturnOffset.store(200);
		REQUIRE(FFileHelper::SaveStringToFile(
			TEXT("int HotCompute(int X) { return X + 2; }\n"),
			*ScriptPath));
		REQUIRE(Engine->ReloadSources(EAngelscriptSourceReloadMode::Compatible) == EAngelscriptSourceReloadResult::Applied);

		asIScriptFunction* FnV2 = FindFunction(*Engine, "HotJitModule", "HotCompute");
		REQUIRE(FnV2 != nullptr);
		REQUIRE(static_cast<asCScriptFunction*>(FnV2)->HasJITBinding());
		const int32 CompilesAfterV2 = CountersA.CompileCalls.load();
		const int32 ReleasedAfterV2 = CountersA.ReleasedLeases.load();
		CHECK(CompilesAfterV2 > CompilesAfterV1);
		CHECK(ReleasedAfterV2 > ReleasedAfterV1);

		CHECK(CallIntArgIntReturn(*Engine, FnV2, 5) == 205);
		CHECK(CountersA.ExecuteCalls.load() == 2);

		// v3: second soft reload retires v2 and compiles v3
		CountersA.ReturnOffset.store(300);
		REQUIRE(FFileHelper::SaveStringToFile(
			TEXT("int HotCompute(int X) { return X * 10 + 3; }\n"),
			*ScriptPath));
		REQUIRE(Engine->ReloadSources(EAngelscriptSourceReloadMode::Compatible) == EAngelscriptSourceReloadResult::Applied);

		asIScriptFunction* FnV3 = FindFunction(*Engine, "HotJitModule", "HotCompute");
		REQUIRE(FnV3 != nullptr);
		REQUIRE(static_cast<asCScriptFunction*>(FnV3)->HasJITBinding());
		CHECK(CountersA.CompileCalls.load() > CompilesAfterV2);
		CHECK(CountersA.ReleasedLeases.load() > ReleasedAfterV2);

		CHECK(CallIntArgIntReturn(*Engine, FnV3, 5) == 305);
		CHECK(CountersA.ExecuteCalls.load() == 3);

		// Reconfigure to VMOnly: verify underlying VM bytecode is v3 (5 * 10 + 3 = 53), never stale v1 (6) or v2 (7)
		FAngelscriptJITCoordinator* Coordinator = Engine->GetJITCoordinator();
		REQUIRE(Coordinator != nullptr);
		FAngelscriptJITCoordinatorConfig InterpConfig = Coordinator->GetConfig();
		InterpConfig.ExecutionMode = EAngelscriptJITExecutionMode::VMOnly;
		REQUIRE(Coordinator->Reconfigure(InterpConfig, *Engine));

		CHECK_FALSE(static_cast<asCScriptFunction*>(FnV3)->HasJITBinding());
		CHECK(CallIntArgIntReturn(*Engine, FnV3, 5) == 53);
		CHECK(CountersA.ExecuteCalls.load() == 3);
	}

	// All JIT code leases must be released on shutdown
	CHECK(CountersA.LiveLeases.load() == 0);
}

TEST_CASE("AngelscriptRuntimeJIT.HotReload.ExecutionEpochDefersRetirementUntilEpochLeaves", "[RuntimeJIT][HotReload]")
{
	using namespace RuntimeJITHotReloadTests_Private;
	using namespace AngelscriptJITDiffHarness;
	FScopedJITCVars Guard;

	auto& CountersA = RuntimeJITMockState::GetCountersA();
	CountersA.Reset(100);

	const FString SourceRoot = MakeTempSourceDir(TEXT("jit-epoch"));
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
	};

	const FString ScriptPath = SourceRoot / TEXT("EpochJitModule.as");
	REQUIRE(FFileHelper::SaveStringToFile(
		TEXT("int EpochCompute(int X) { return X + 11; }\n"),
		*ScriptPath));

	{
		TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(
			MakeMockARuntimeJITConfig(),
			FAngelscriptEngineDependencies{});
		ON_SCOPE_EXIT
		{
			Engine->Shutdown();
		};

		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = FString::Printf(
			TEXT("/Script/RuntimeJITEpochReload_%s"),
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
		Req.bEnableModuleCache = false;
		Req.DebugServerPort = 0;

		Engine->Start(Req);
		REQUIRE(Engine->IsReady());

		FAngelscriptJITCoordinator* Coordinator = Engine->GetJITCoordinator();
		REQUIRE(Coordinator != nullptr);

		asIScriptFunction* FnV1 = FindFunction(*Engine, "EpochJitModule", "EpochCompute");
		REQUIRE(FnV1 != nullptr);
		REQUIRE(static_cast<asCScriptFunction*>(FnV1)->HasJITBinding());
		CHECK(CallIntArgIntReturn(*Engine, FnV1, 4) == 104);

		const int32 ReleasedBeforeReload = CountersA.ReleasedLeases.load();

		// Enter an active execution epoch before reloading so old JIT code cannot be freed mid-frame
		Coordinator->EnterExecutionEpoch();

		CountersA.ReturnOffset.store(250);
		REQUIRE(FFileHelper::SaveStringToFile(
			TEXT("int EpochCompute(int X) { return X + 22; }\n"),
			*ScriptPath));
		REQUIRE(Engine->ReloadSources(EAngelscriptSourceReloadMode::Compatible) == EAngelscriptSourceReloadResult::Applied);

		// While inside epoch, deferred retirement keeps old lease alive
		CHECK(CountersA.ReleasedLeases.load() == ReleasedBeforeReload);

		// Leaving epoch drains deferred retired bindings safely
		Coordinator->LeaveExecutionEpoch();
		CHECK(CountersA.ReleasedLeases.load() > ReleasedBeforeReload);

		asIScriptFunction* FnV2 = FindFunction(*Engine, "EpochJitModule", "EpochCompute");
		REQUIRE(FnV2 != nullptr);
		REQUIRE(static_cast<asCScriptFunction*>(FnV2)->HasJITBinding());
		CHECK(CallIntArgIntReturn(*Engine, FnV2, 4) == 254);
	}

	CHECK(CountersA.LiveLeases.load() == 0);
}

TEST_CASE("AngelscriptRuntimeJIT.HotReload.CompileFailurePreservesActiveJITAndRecovers", "[RuntimeJIT][HotReload]")
{
	using namespace RuntimeJITHotReloadTests_Private;
	using namespace AngelscriptJITDiffHarness;
	FScopedJITCVars Guard;

	auto& CountersA = RuntimeJITMockState::GetCountersA();
	CountersA.Reset(100);

	const FString SourceRoot = MakeTempSourceDir(TEXT("jit-rollback"));
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
	};

	const FString ScriptPath = SourceRoot / TEXT("RollbackJitModule.as");
	REQUIRE(FFileHelper::SaveStringToFile(
		TEXT("int SafeCompute(int X) { return X + 1; }\n"),
		*ScriptPath));

	{
		TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(
			MakeMockARuntimeJITConfig(),
			FAngelscriptEngineDependencies{});
		ON_SCOPE_EXIT
		{
			Engine->Shutdown();
		};

		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = FString::Printf(
			TEXT("/Script/RuntimeJITRollbackReload_%s"),
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
		Req.bEnableModuleCache = false;
		Req.DebugServerPort = 0;

		Engine->Start(Req);
		REQUIRE(Engine->IsReady());

		asIScriptFunction* FnV1 = FindFunction(*Engine, "RollbackJitModule", "SafeCompute");
		REQUIRE(FnV1 != nullptr);
		REQUIRE(static_cast<asCScriptFunction*>(FnV1)->HasJITBinding());
		CHECK(CallIntArgIntReturn(*Engine, FnV1, 7) == 107);

		// Invalid syntax reload fails cleanly without breaking active v1 JIT binding
		REQUIRE(FFileHelper::SaveStringToFile(
			TEXT("int SafeCompute(int X) { return @@@; }\n"),
			*ScriptPath));
		REQUIRE(Engine->ReloadSources(EAngelscriptSourceReloadMode::Compatible) == EAngelscriptSourceReloadResult::Failed);

		asIScriptFunction* FnAfterFail = FindFunction(*Engine, "RollbackJitModule", "SafeCompute");
		REQUIRE(FnAfterFail != nullptr);
		CHECK(static_cast<asCScriptFunction*>(FnAfterFail)->HasJITBinding());
		CHECK(CallIntArgIntReturn(*Engine, FnAfterFail, 7) == 107);

		// Recovery to valid v2 compiles new JIT binding and retires v1
		const int32 ReleasedBeforeRecover = CountersA.ReleasedLeases.load();
		CountersA.ReturnOffset.store(400);
		REQUIRE(FFileHelper::SaveStringToFile(
			TEXT("int SafeCompute(int X) { return X + 99; }\n"),
			*ScriptPath));
		REQUIRE(Engine->ReloadSources(EAngelscriptSourceReloadMode::Compatible) == EAngelscriptSourceReloadResult::Applied);

		asIScriptFunction* FnV2 = FindFunction(*Engine, "RollbackJitModule", "SafeCompute");
		REQUIRE(FnV2 != nullptr);
		REQUIRE(static_cast<asCScriptFunction*>(FnV2)->HasJITBinding());
		CHECK(CountersA.ReleasedLeases.load() > ReleasedBeforeRecover);
		CHECK(CallIntArgIntReturn(*Engine, FnV2, 7) == 407);
	}

	CHECK(CountersA.LiveLeases.load() == 0);
}

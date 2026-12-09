#include "CoreMinimal.h"
#include "catch2/catch_test_macros.hpp"

#include "ClassGenerator/ASFunction.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "Framework/JIT/AngelscriptJITDiffHarness.h"
#include "Framework/JIT/AngelscriptJITTestCatalog.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/ScopeExit.h"
#include "RuntimeJIT/AngelscriptJITConfiguration.h"
#include "RuntimeJIT/AngelscriptJITCoordinator.h"
#include "RuntimeJIT/AngelscriptJITDiagnostics.h"
#include "RuntimeJIT/AngelscriptRuntimeJITBackendRegistry.h"
#include "RuntimeJIT/AngelscriptRuntimeJITHelpers.h"
#include "RuntimeJITMockBackends.h"

#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

namespace RuntimeJITCoreContractTestsPrivate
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
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.JIT.Mode"))) OldMode = V->GetString();
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.Backend"))) OldBackend = V->GetString();
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.CompilePolicy"))) OldPolicy = V->GetString();
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.HotThreshold"))) OldThreshold = V->GetInt();
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.FunctionFilter"))) OldFilter = V->GetString();

			UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
			OldSettingMode = Settings->JITExecutionMode;
			OldSettingBackend = Settings->RuntimeJITBackendClass;
			OldSettingPolicy = Settings->RuntimeJITCompilePolicy;
			OldSettingThreshold = Settings->RuntimeJITHotThreshold;

			ResetAll();
		}

		void ResetAll()
		{
			IConsoleManager& CM = IConsoleManager::Get();
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.JIT.Mode"))) V->Set(TEXT(""));
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.Backend"))) V->Set(TEXT(""));
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.CompilePolicy"))) V->Set(TEXT(""));
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.HotThreshold"))) V->Set(-1);
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.FunctionFilter"))) V->Set(TEXT(""));

			UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
			Settings->JITExecutionMode = EAngelscriptJITExecutionMode::Auto;
			Settings->RuntimeJITBackendClass = nullptr;
			Settings->RuntimeJITCompilePolicy = EAngelscriptRuntimeJITCompilePolicy::EagerSync;
			Settings->RuntimeJITHotThreshold = 16;
		}

		~FScopedJITCVars()
		{
			IConsoleManager& CM = IConsoleManager::Get();
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.JIT.Mode"))) V->Set(*OldMode);
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.Backend"))) V->Set(*OldBackend);
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.CompilePolicy"))) V->Set(*OldPolicy);
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.HotThreshold"))) V->Set(OldThreshold);
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.FunctionFilter"))) V->Set(*OldFilter);

			UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
			Settings->JITExecutionMode = OldSettingMode;
			Settings->RuntimeJITBackendClass = OldSettingBackend;
			Settings->RuntimeJITCompilePolicy = OldSettingPolicy;
			Settings->RuntimeJITHotThreshold = OldSettingThreshold;
		}
	};

	static FAngelscriptInMemorySource MakeSource(const FString& Path, const FString& Code)
	{
		FAngelscriptInMemorySource Src;
		Src.VirtualPath = Path;
		FTCHARToUTF8 Utf8(*Code);
		Src.SourceBytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
		return Src;
	}
}

TEST_CASE("AngelscriptRuntimeJIT.ReflectionDiscoveryAndStatusCommand", "[RuntimeJIT][Discovery]")
{
	using namespace RuntimeJITCoreContractTestsPrivate;
	FScopedJITCVars Guard;

	const TArray<FAngelscriptRuntimeJITDiscoveredBackend> Discovered =
		FAngelscriptRuntimeJITBackendRegistry::DiscoverAll();
	bool bFoundA = false;
	bool bFoundB = false;
	for (const FAngelscriptRuntimeJITDiscoveredBackend& Entry : Discovered)
	{
		if (Entry.Metadata.BackendId.ToString() == TEXT("mock-a"))
		{
			bFoundA = Entry.bAvailable && Entry.bMetadataValid;
		}
		if (Entry.Metadata.BackendId.ToString() == TEXT("mock-b"))
		{
			bFoundB = Entry.bAvailable && Entry.bMetadataValid;
		}
	}
	CHECK(bFoundA);
	CHECK(bFoundB);

	// Resolve by BackendId AND by UClass name (case-insensitive)
	FAngelscriptRuntimeJITBackendId ResolvedId;
	REQUIRE(FAngelscriptRuntimeJITBackendRegistry::TryResolveBackendId(TEXT("mock-a"), ResolvedId));
	CHECK(ResolvedId.ToString() == TEXT("mock-a"));
	REQUIRE(FAngelscriptRuntimeJITBackendRegistry::TryResolveBackendId(TEXT("AngelscriptMockRuntimeJITBackendB"), ResolvedId));
	CHECK(ResolvedId.ToString() == TEXT("mock-b"));
	REQUIRE(FAngelscriptRuntimeJITBackendRegistry::TryResolveBackendId(TEXT("UAngelscriptMockRuntimeJITBackendA"), ResolvedId));
	CHECK(ResolvedId.ToString() == TEXT("mock-a"));

	// Status report lists dynamically discovered backends with zero hardcoding
	const FString Status = FAngelscriptJITDiagnostics::CaptureStatusText(nullptr);
	CHECK(Status.Contains(TEXT("mock-a")));
	CHECK(Status.Contains(TEXT("mock-b")));
}

TEST_CASE("AngelscriptRuntimeJIT.ConfigPrecedenceSettingsCVarAndEngineConfig", "[RuntimeJIT][Config]")
{
	using namespace RuntimeJITCoreContractTestsPrivate;
	FScopedJITCVars Guard;
	IConsoleManager& CM = IConsoleManager::Get();

	// 1. Settings alone when CVars are empty/-1
	UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
	Settings->JITExecutionMode = EAngelscriptJITExecutionMode::RuntimeOnly;
	Settings->RuntimeJITBackendClass = UAngelscriptMockRuntimeJITBackendA::StaticClass();
	Settings->RuntimeJITCompilePolicy = EAngelscriptRuntimeJITCompilePolicy::HotThreshold;
	Settings->RuntimeJITHotThreshold = 24;

	FAngelscriptEngineConfig BaseConfig;
	BaseConfig.bIgnoreProcessCommandLineForJIT = true;
	{
		const FAngelscriptJITCoordinatorConfig Effective =
			FAngelscriptJITConfiguration::ResolveEffectiveConfig(BaseConfig);
		CHECK(Effective.ExecutionMode == EAngelscriptJITExecutionMode::RuntimeOnly);
		CHECK(Effective.RuntimeBackendId.ToString() == TEXT("mock-a"));
		CHECK(Effective.RuntimeCompilePolicy == EAngelscriptRuntimeJITCompilePolicy::HotThreshold);
		CHECK(Effective.RuntimeHotThreshold == 24);
	}

	// 2. CVars override Settings
	CM.FindConsoleVariable(TEXT("as.JIT.Mode"))->Set(TEXT("auto"));
	CM.FindConsoleVariable(TEXT("as.RuntimeJIT.Backend"))->Set(TEXT("mock-b"));
	CM.FindConsoleVariable(TEXT("as.RuntimeJIT.CompilePolicy"))->Set(TEXT("lazy-first-call"));
	CM.FindConsoleVariable(TEXT("as.RuntimeJIT.HotThreshold"))->Set(7);
	CM.FindConsoleVariable(TEXT("as.RuntimeJIT.FunctionFilter"))->Set(TEXT("Compute"));
	{
		const FAngelscriptJITCoordinatorConfig Effective =
			FAngelscriptJITConfiguration::ResolveEffectiveConfig(BaseConfig);
		CHECK(Effective.ExecutionMode == EAngelscriptJITExecutionMode::Auto);
		CHECK(Effective.RuntimeBackendId.ToString() == TEXT("mock-b"));
		CHECK(Effective.RuntimeCompilePolicy == EAngelscriptRuntimeJITCompilePolicy::LazyFirstCall);
		CHECK(Effective.RuntimeHotThreshold == 7);
		CHECK(Effective.RuntimeFunctionFilter == TEXT("Compute"));
	}

	// 3. Explicit EngineConfig overrides CVars
	FAngelscriptRuntimeJITBackendId MockAId;
	FAngelscriptRuntimeJITBackendId::TryParse(TEXT("mock-a"), MockAId);
	BaseConfig.JITExecutionModeOverride = EAngelscriptJITExecutionMode::VMOnly;
	BaseConfig.RuntimeJITBackendOverride = MockAId;
	BaseConfig.RuntimeJITCompilePolicyOverride = EAngelscriptRuntimeJITCompilePolicy::EagerBackground;
	BaseConfig.RuntimeJITHotThresholdOverride = 3;
	{
		const FAngelscriptJITCoordinatorConfig Effective =
			FAngelscriptJITConfiguration::ResolveEffectiveConfig(BaseConfig);
		CHECK(Effective.ExecutionMode == EAngelscriptJITExecutionMode::VMOnly);
		CHECK(Effective.RuntimeBackendId.ToString() == TEXT("mock-a"));
		CHECK(Effective.RuntimeCompilePolicy == EAngelscriptRuntimeJITCompilePolicy::EagerBackground);
		CHECK(Effective.RuntimeHotThreshold == 3);
	}

	// 4. Unknown CVar backend degrades cleanly to VM with error
	FAngelscriptEngineConfig CleanConfig;
	CleanConfig.bIgnoreProcessCommandLineForJIT = true;
	CM.FindConsoleVariable(TEXT("as.RuntimeJIT.Backend"))->Set(TEXT("nonexistent_backend_$$$"));
	{
		const FAngelscriptJITCoordinatorConfig Effective =
			FAngelscriptJITConfiguration::ResolveEffectiveConfig(CleanConfig);
		CHECK(!Effective.RuntimeBackendId.IsValid());
		CHECK(!Effective.bRuntimeConfigurationValid);
		CHECK(Effective.ConfigurationError.Contains(TEXT("nonexistent_backend_$$$")));
	}
}

TEST_CASE("AngelscriptRuntimeJIT.AllFourCompilePoliciesAndLeaseDrain", "[RuntimeJIT][Policies]")
{
	using namespace RuntimeJITCoreContractTestsPrivate;
	using namespace AngelscriptJITDiffHarness;
	FScopedJITCVars Guard;

	const FString ScriptCode = TEXT("int AddTen(int x) { return x + 10; }\n");

	// Helper to run one policy scenario
	auto RunPolicyTest = [&](const EAngelscriptRuntimeJITCompilePolicy Policy, const uint32 Threshold)
	{
		RuntimeJITMockState::GetCountersA().Reset(100); // MockA returns x + 100 vs VM x + 10

		FAngelscriptEngineConfig EngineConfig;
		EngineConfig.bIgnoreProcessCommandLineForJIT = true;
		EngineConfig.JITExecutionModeOverride = EAngelscriptJITExecutionMode::RuntimeOnly;
		FAngelscriptRuntimeJITBackendId MockAId;
		FAngelscriptRuntimeJITBackendId::TryParse(TEXT("mock-a"), MockAId);
		EngineConfig.RuntimeJITBackendOverride = MockAId;
		EngineConfig.RuntimeJITCompilePolicyOverride = Policy;
		EngineConfig.RuntimeJITHotThresholdOverride = Threshold;

		{
			TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
			ON_SCOPE_EXIT { Engine->Shutdown(); };

			FAngelscriptEngineStartupRequest Req{ true, true };
			Req.InMemorySources.Add(MakeSource(TEXT("PolicyTest.as"), ScriptCode));
			Req.ScriptPackageName = FString::Printf(TEXT("/Script/RuntimeJITPolicy_%u"), static_cast<uint32>(Policy));
			Engine->Start(Req);
			INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
			REQUIRE(Engine->IsReady());

			asIScriptFunction* Fn = FindFunction(*Engine, "PolicyTest", "AddTen");
			REQUIRE(Fn != nullptr);

			if (Policy == EAngelscriptRuntimeJITCompilePolicy::EagerSync)
			{
				const FCallOutcome Res = ExecuteFunction(*Engine, Fn, EJITArgKind::Int32, { FJITArg::I32(5) });
				REQUIRE(Res.bSucceeded);
				CHECK(Res.bDispatchedViaRuntimeJIT);
				CHECK(static_cast<int32>(Res.Result) == 105);
			}
			else if (Policy == EAngelscriptRuntimeJITCompilePolicy::EagerBackground)
			{
				// Poll safe point until background compile publishes
				for (int32 Wait = 0; Wait < 100 && !static_cast<asCScriptFunction*>(Fn)->HasJITBinding(); ++Wait)
				{
					FPlatformProcess::Sleep(0.005f);
					Engine->GetJITCoordinator()->ProcessRuntimeSafePoint(*Engine);
				}
				const FCallOutcome Res = ExecuteFunction(*Engine, Fn, EJITArgKind::Int32, { FJITArg::I32(5) });
				REQUIRE(Res.bSucceeded);
				CHECK(Res.bDispatchedViaRuntimeJIT);
				CHECK(static_cast<int32>(Res.Result) == 105);
			}
			else if (Policy == EAngelscriptRuntimeJITCompilePolicy::LazyFirstCall)
			{
				CHECK(!static_cast<asCScriptFunction*>(Fn)->HasJITBinding());
				// Call #1 runs on VM and triggers OnJITEntry
				const FCallOutcome Call1 = ExecuteFunction(*Engine, Fn, EJITArgKind::Int32, { FJITArg::I32(5) });
				REQUIRE(Call1.bSucceeded);
				CHECK(!Call1.bDispatchedViaRuntimeJIT);
				CHECK(static_cast<int32>(Call1.Result) == 15);

				// Safe point publishes the compiled binding
				Engine->GetJITCoordinator()->ProcessRuntimeSafePoint(*Engine);
				const FCallOutcome Call2 = ExecuteFunction(*Engine, Fn, EJITArgKind::Int32, { FJITArg::I32(5) });
				REQUIRE(Call2.bSucceeded);
				CHECK(Call2.bDispatchedViaRuntimeJIT);
				CHECK(static_cast<int32>(Call2.Result) == 105);
			}
			else if (Policy == EAngelscriptRuntimeJITCompilePolicy::HotThreshold)
			{
				CHECK(!static_cast<asCScriptFunction*>(Fn)->HasJITBinding());
				for (uint32 CallIdx = 1; CallIdx < Threshold; ++CallIdx)
				{
					const FCallOutcome ColdCall = ExecuteFunction(*Engine, Fn, EJITArgKind::Int32, { FJITArg::I32(5) });
					REQUIRE(ColdCall.bSucceeded);
					CHECK(!ColdCall.bDispatchedViaRuntimeJIT);
					CHECK(static_cast<int32>(ColdCall.Result) == 15);
					Engine->GetJITCoordinator()->ProcessRuntimeSafePoint(*Engine);
					CHECK(RuntimeJITMockState::GetCountersA().CompileCalls.load() == 0);
				}
				// Call #Threshold hits hot threshold and compiles
				const FCallOutcome HotTrigger = ExecuteFunction(*Engine, Fn, EJITArgKind::Int32, { FJITArg::I32(5) });
				REQUIRE(HotTrigger.bSucceeded);
				CHECK(static_cast<int32>(HotTrigger.Result) == 15);
				CHECK(RuntimeJITMockState::GetCountersA().CompileCalls.load() == 1);

				Engine->GetJITCoordinator()->ProcessRuntimeSafePoint(*Engine);
				const FCallOutcome PostHot = ExecuteFunction(*Engine, Fn, EJITArgKind::Int32, { FJITArg::I32(5) });
				REQUIRE(PostHot.bSucceeded);
				CHECK(PostHot.bDispatchedViaRuntimeJIT);
				CHECK(static_cast<int32>(PostHot.Result) == 105);
			}
		}

		// Verify 100% CodeLease drain after engine shutdown
		CHECK(RuntimeJITMockState::GetCountersA().LiveLeases.load() == 0);
		CHECK(RuntimeJITMockState::GetCountersA().ReleasedLeases.load() >= 1);
	};

	RunPolicyTest(EAngelscriptRuntimeJITCompilePolicy::EagerSync, 1);
	RunPolicyTest(EAngelscriptRuntimeJITCompilePolicy::EagerBackground, 1);
	RunPolicyTest(EAngelscriptRuntimeJITCompilePolicy::LazyFirstCall, 1);
	RunPolicyTest(EAngelscriptRuntimeJITCompilePolicy::HotThreshold, 3);
}

TEST_CASE("AngelscriptRuntimeJIT.LiveUASFunctionHotSwitchBetweenVMAndDualBackends", "[RuntimeJIT][HotSwitch]")
{
	using namespace RuntimeJITCoreContractTestsPrivate;
	using namespace AngelscriptJITDiffHarness;
	FScopedJITCVars Guard;
	IConsoleManager& CM = IConsoleManager::Get();

	RuntimeJITMockState::GetCountersA().Reset(1000);
	RuntimeJITMockState::GetCountersB().Reset(2000);

	// Start in VM mode via CVars (no EngineConfig override so live CVar changes take effect!)
	CM.FindConsoleVariable(TEXT("as.JIT.Mode"))->Set(TEXT("vm"));
	CM.FindConsoleVariable(TEXT("as.RuntimeJIT.Backend"))->Set(TEXT("none"));

	const FString ScriptCode = TEXT(
		"class UHotSwitchTarget : UObject\n"
		"{\n"
		"    UFUNCTION()\n"
		"    int Compute(int x)\n"
		"    {\n"
		"        return x + 1;\n"
		"    }\n"
		"}\n"
		"int FreeCompute(int x) { return x + 1; }\n");

	FAngelscriptEngineConfig EngineConfig;
	EngineConfig.bIgnoreProcessCommandLineForJIT = true;
	{
		TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
		ON_SCOPE_EXIT { Engine->Shutdown(); };

		FAngelscriptEngineStartupRequest Req{ true, true };
		Req.InMemorySources.Add(MakeSource(TEXT("HotSwitchMod.as"), ScriptCode));
		Req.ScriptPackageName = TEXT("/Script/RuntimeJITHotSwitch");
		Engine->Start(Req);
		INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
		REQUIRE(Engine->IsReady());

		UClass* TargetClass = Engine->FindScriptClass(TEXT("UHotSwitchTarget"));
		REQUIRE(TargetClass != nullptr);
		UASFunction* AsFunc = Cast<UASFunction>(TargetClass->FindFunctionByName(TEXT("Compute")));
		REQUIRE(AsFunc != nullptr);
		asIScriptFunction* FreeFn = FindFunction(*Engine, "HotSwitchMod", "FreeCompute");
		REQUIRE(FreeFn != nullptr);

		// Phase 1: Pure VM
		CHECK(AsFunc->GetActiveJITTier() == EAngelscriptJITExecutionTier::VM);
		CHECK(!AsFunc->HasActiveJITBinding());
		{
			const FCallOutcome R = ExecuteFunction(*Engine, FreeFn, EJITArgKind::Int32, { FJITArg::I32(7) });
			REQUIRE(R.bSucceeded);
			CHECK(!R.bDispatchedViaRuntimeJIT);
			CHECK(static_cast<int32>(R.Result) == 8);
		}

		// Phase 2: Live hot-switch via CVars to mock-a (NO restart, SAME UASFunction!)
		CM.FindConsoleVariable(TEXT("as.JIT.Mode"))->Set(TEXT("runtime"));
		CM.FindConsoleVariable(TEXT("as.RuntimeJIT.Backend"))->Set(TEXT("mock-a"));
		CHECK(AsFunc->GetActiveJITTier() == EAngelscriptJITExecutionTier::Runtime);
		CHECK(AsFunc->HasActiveJITBinding());
		CHECK(AsFunc->GetActiveRuntimeJITBackendId().ToString() == TEXT("mock-a"));
		{
			const FCallOutcome R = ExecuteFunction(*Engine, FreeFn, EJITArgKind::Int32, { FJITArg::I32(7) });
			REQUIRE(R.bSucceeded);
			CHECK(R.bDispatchedViaRuntimeJIT);
			CHECK(static_cast<int32>(R.Result) == 1007);
		}

		// Phase 3: Live hot-switch via CVar to mock-b (old mock-a leases must drain to 0!)
		CM.FindConsoleVariable(TEXT("as.RuntimeJIT.Backend"))->Set(TEXT("mock-b"));
		CHECK(AsFunc->GetActiveJITTier() == EAngelscriptJITExecutionTier::Runtime);
		CHECK(AsFunc->GetActiveRuntimeJITBackendId().ToString() == TEXT("mock-b"));
		CHECK(RuntimeJITMockState::GetCountersA().LiveLeases.load() == 0);
		{
			const FCallOutcome R = ExecuteFunction(*Engine, FreeFn, EJITArgKind::Int32, { FJITArg::I32(7) });
			REQUIRE(R.bSucceeded);
			CHECK(R.bDispatchedViaRuntimeJIT);
			CHECK(static_cast<int32>(R.Result) == 2007);
		}

		// Phase 4: Live hot-switch back to VM (old mock-b leases must drain to 0!)
		CM.FindConsoleVariable(TEXT("as.JIT.Mode"))->Set(TEXT("vm"));
		CHECK(AsFunc->GetActiveJITTier() == EAngelscriptJITExecutionTier::VM);
		CHECK(!AsFunc->HasActiveJITBinding());
		CHECK(RuntimeJITMockState::GetCountersB().LiveLeases.load() == 0);
		{
			const FCallOutcome R = ExecuteFunction(*Engine, FreeFn, EJITArgKind::Int32, { FJITArg::I32(7) });
			REQUIRE(R.bSucceeded);
			CHECK(!R.bDispatchedViaRuntimeJIT);
			CHECK(static_cast<int32>(R.Result) == 8);
		}

		// Verify as.JIT.Status reflects live state cleanly
		const FString StatusText = FAngelscriptJITDiagnostics::CaptureStatusText(Engine.Get());
		CHECK(StatusText.Contains(TEXT("VMOnly")));
		CHECK(StatusText.Contains(TEXT("mock-a")));
		CHECK(StatusText.Contains(TEXT("mock-b")));
	}

	CHECK(RuntimeJITMockState::GetCountersA().LiveLeases.load() == 0);
	CHECK(RuntimeJITMockState::GetCountersB().LiveLeases.load() == 0);
}

TEST_CASE("AngelscriptRuntimeJIT.ABIRev3SnapshotLoopSuspendSwitchAndInjectedFactory", "[RuntimeJIT][ABI]")
{
	using namespace RuntimeJITCoreContractTestsPrivate;
	using namespace AngelscriptJITDiffHarness;
	FScopedJITCVars Guard;

	RuntimeJITMockState::FBackendCounters LocalCounters;
	LocalCounters.Reset(500);
	RuntimeJITMockState::FInjectedMockFactory InjectedFactory(
		TEXT("injected-mock"),
		TEXT("Injected Mock Backend"),
		&LocalCounters,
		&RuntimeJITMockState::MockEntryA);

	// Verify a loop (with asBC_SUSPEND) + dense switch (asBC_JMPP) + script call (SymbolTable)
	// are ALL captured cleanly under ABI Rev 3 without misclassifying as SuspendOrLatent.
	const FString ScriptCode = TEXT(
		"int Leaf(int v) { return v * 2; }\n"
		"int LoopAndSwitch(int n)\n"
		"{\n"
		"    int acc = 0;\n"
		"    for (int i = 0; i < n; ++i)\n"
		"    {\n"
		"        switch (i % 4)\n"
		"        {\n"
		"            case 0: acc += 1; break;\n"
		"            case 1: acc += 2; break;\n"
		"            case 2: acc += 3; break;\n"
		"            case 3: acc += Leaf(i); break;\n"
		"        }\n"
		"    }\n"
		"    return acc;\n"
		"}\n");

	FAngelscriptEngineConfig EngineConfig;
	EngineConfig.bIgnoreProcessCommandLineForJIT = true;
	EngineConfig.JITExecutionModeOverride = EAngelscriptJITExecutionMode::RuntimeOnly;
	FAngelscriptRuntimeJITBackendId InjectedId;
	FAngelscriptRuntimeJITBackendId::TryParse(TEXT("injected-mock"), InjectedId);
	EngineConfig.RuntimeJITBackendOverride = InjectedId;
	EngineConfig.RuntimeJITCompilePolicyOverride = EAngelscriptRuntimeJITCompilePolicy::EagerSync;
	EngineConfig.RuntimeJITFunctionFilterOverride = TEXT("LoopAndSwitch");
	EngineConfig.InjectedRuntimeJITFactories.Add(&InjectedFactory);

	{
		TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
		ON_SCOPE_EXIT { Engine->Shutdown(); };

		FAngelscriptEngineStartupRequest Req{ true, true };
		Req.InMemorySources.Add(MakeSource(TEXT("AbiTest.as"), ScriptCode));
		Req.ScriptPackageName = TEXT("/Script/RuntimeJITAbiTest");
		Engine->Start(Req);
		INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
		REQUIRE(Engine->IsReady());

		// FunctionFilter should have compiled ONLY LoopAndSwitch (not Leaf!)
		CHECK(LocalCounters.CompileCalls.load() == 1);
		CHECK(LocalCounters.bLastHadHelperTable.load() == true);
		CHECK(LocalCounters.LastSymbolCount.load() >= 1);
		CHECK(LocalCounters.LastProfile.load() != EAngelscriptRuntimeJITFunctionProfile::SuspendOrLatent);

		asIScriptFunction* LeafFn = FindFunction(*Engine, "AbiTest", "Leaf");
		asIScriptFunction* LoopFn = FindFunction(*Engine, "AbiTest", "LoopAndSwitch");
		REQUIRE(LeafFn != nullptr);
		REQUIRE(LoopFn != nullptr);
		CHECK(!static_cast<asCScriptFunction*>(LeafFn)->HasJITBinding());
		CHECK(static_cast<asCScriptFunction*>(LoopFn)->HasJITBinding());
	}

	CHECK(LocalCounters.LiveLeases.load() == 0);
	CHECK(LocalCounters.ReleasedLeases.load() == 1);
}

TEST_CASE("AngelscriptRuntimeJIT.SharedTestCodeInMemoryCatalogLoadsCleanly", "[RuntimeJIT][Catalog]")
{
	using namespace RuntimeJITCoreContractTestsPrivate;
	using namespace AngelscriptJITDiffHarness;
	FScopedJITCVars Guard;

	TArray<FAngelscriptInMemorySource> SuiteSources;
	TArray<FString> CaseIds;
	FString Error;
	REQUIRE(AngelscriptJITTestCatalog::BuildCuratedInMemorySources(SuiteSources, CaseIds, Error));
	CHECK(SuiteSources.Num() >= 20);

	FAngelscriptEngineConfig EngineConfig;
	EngineConfig.bIgnoreProcessCommandLineForJIT = true;
	EngineConfig.JITExecutionModeOverride = EAngelscriptJITExecutionMode::VMOnly;
	TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
	ON_SCOPE_EXIT { Engine->Shutdown(); };

	FAngelscriptEngineStartupRequest Req{ true, true };
	Req.InMemorySources = MoveTemp(SuiteSources);
	Req.ScriptPackageName = TEXT("/Script/RuntimeJITSharedCatalog");
	Engine->Start(Req);
	INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
	REQUIRE(Engine->IsReady());

	// Verify shared diff harness executes curated D1/D2/D3 cases cleanly in-memory
	asIScriptFunction* Fn = FindFunction(*Engine, "JITSuite_D1_Primitives", "D1_IntArithmetic");
	REQUIRE(Fn != nullptr);
	const FCallOutcome Res = ExecuteFunction(*Engine, Fn, EJITArgKind::Int32, { FJITArg::I32(17), FJITArg::I32(5) });
	REQUIRE(Res.bSucceeded);
	CHECK(!Res.bThrewException);
}

TEST_CASE("AngelscriptRuntimeJIT.AutoCorpusTopicJITDiscovery", "[RuntimeJIT][Catalog][JIT]")
{
	TArray<AngelscriptJITTestCatalog::FAutoCorpusEntry> Candidates;
	TArray<AngelscriptJITTestCatalog::FSkippedCorpusEntry> Skipped;
	AngelscriptJITTestCatalog::DiscoverAutoCorpusCandidates(
		AngelscriptJITTestCatalog::EJITCorpusProfile::Default,
		Candidates,
		Skipped,
		4096);

	CHECK(Candidates.Num() > 0);
	bool bSawContainerJit = false;
	bool bSawLanguageJit = false;
	bool bSawUnrealCoreJit = false;
	for (const AngelscriptJITTestCatalog::FAutoCorpusEntry& Entry : Candidates)
	{
		if (Entry.FileTag.StartsWith(TEXT("Containers/TArray/"), ESearchCase::IgnoreCase))
		{
			bSawContainerJit = true;
		}
		else if (Entry.FileTag.StartsWith(TEXT("Language/"), ESearchCase::IgnoreCase))
		{
			bSawLanguageJit = true;
		}
		else if (Entry.FileTag.StartsWith(TEXT("Unreal/Core/"), ESearchCase::IgnoreCase))
		{
			bSawUnrealCoreJit = true;
		}
		CHECK(!Entry.FileTag.Contains(TEXT("CompileFail"), ESearchCase::IgnoreCase));
		CHECK(!Entry.FileTag.Contains(TEXT("RuntimeFail"), ESearchCase::IgnoreCase));
	}
	CHECK(bSawContainerJit);
	CHECK(bSawLanguageJit);
	CHECK(bSawUnrealCoreJit);
}

TEST_CASE("AngelscriptRuntimeJIT.StaticPreferredAndExecutionEpochDrain", "[RuntimeJIT][StaticPreferred]")
{
	using namespace RuntimeJITCoreContractTestsPrivate;
	using namespace AngelscriptJITDiffHarness;
	FScopedJITCVars Guard;

	RuntimeJITMockState::FBackendCounters LocalCounters;
	LocalCounters.Reset(700);
	RuntimeJITMockState::FInjectedMockFactory InjectedFactory(
		TEXT("static-pref-mock"),
		TEXT("Static Preferred Mock Backend"),
		&LocalCounters,
		&RuntimeJITMockState::MockEntryA);

	const FString ScriptCode = TEXT(
		"int32 StaticCovered(int32 X) { return X + 100; }\n"
		"int32 RuntimeCovered(int32 X) { return X * 2 + 1; }\n");

	FAngelscriptEngineConfig EngineConfig;
	EngineConfig.bIgnoreProcessCommandLineForJIT = true;
	EngineConfig.JITExecutionModeOverride = EAngelscriptJITExecutionMode::Auto;
	FAngelscriptRuntimeJITBackendId InjectedId;
	FAngelscriptRuntimeJITBackendId::TryParse(TEXT("static-pref-mock"), InjectedId);
	EngineConfig.RuntimeJITBackendOverride = InjectedId;
	EngineConfig.RuntimeJITCompilePolicyOverride = EAngelscriptRuntimeJITCompilePolicy::EagerSync;
	EngineConfig.RuntimeJITFunctionFilterOverride = TEXT("RuntimeCovered");
	EngineConfig.InjectedRuntimeJITFactories.Add(&InjectedFactory);

	{
		TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
		ON_SCOPE_EXIT { Engine->Shutdown(); };

		FAngelscriptEngineStartupRequest Req{ true, true };
		Req.InMemorySources.Add(MakeSource(TEXT("StaticPref.as"), ScriptCode));
		Req.ScriptPackageName = TEXT("/Script/RuntimeJITStaticPref");
		Engine->Start(Req);
		REQUIRE(Engine->IsReady());

		asCScriptFunction* const RuntimeFn = static_cast<asCScriptFunction*>(
			FindFunction(*Engine, "StaticPref", "RuntimeCovered"));
		asCScriptFunction* const StaticFn = static_cast<asCScriptFunction*>(
			FindFunction(*Engine, "StaticPref", "StaticCovered"));
		REQUIRE(RuntimeFn != nullptr);
		REQUIRE(StaticFn != nullptr);

		// In Auto (StaticPreferred) mode: RuntimeCovered receives RuntimeJIT + FastVMEntry,
		// while StaticCovered (filtered out) stays untouched on VM/Static path.
		CHECK(RuntimeFn->HasJITBinding());
		CHECK(RuntimeFn->GetFastVMEntry() != nullptr);
		CHECK(!StaticFn->HasJITBinding());
		CHECK(StaticFn->GetFastVMEntry() == nullptr);

		// Verify Coordinator execution epoch defers runtime code-lease release until outer epoch exits
		asIJITCompiler* const JitCompiler = Engine->GetScriptEngine()->GetJITCompiler();
		REQUIRE(JitCompiler != nullptr);
		JitCompiler->EnterExecutionEpoch();
		FAngelscriptJITCoordinatorConfig VMCfg = FAngelscriptJITConfiguration::ResolveEffectiveConfig(EngineConfig);
		VMCfg.ExecutionMode = EAngelscriptJITExecutionMode::VMOnly;
		REQUIRE(Engine->ReconfigureJIT(VMCfg));
		// Binding is cleared immediately (no new FastVMEntry calls), but lease stays alive inside active epoch
		CHECK(!RuntimeFn->HasJITBinding());
		CHECK(RuntimeFn->GetFastVMEntry() == nullptr);
		CHECK(LocalCounters.LiveLeases.load() == 1);
		JitCompiler->LeaveExecutionEpoch();
		// Leaving the outer epoch drains the deferred retired binding immediately
		CHECK(LocalCounters.LiveLeases.load() == 0);
	}

	CHECK(LocalCounters.LiveLeases.load() == 0);
	CHECK(LocalCounters.ReleasedLeases.load() >= 1);
}

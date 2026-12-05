#include "CoreMinimal.h"
#include "catch2/catch_test_macros.hpp"

#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "Debugging/AngelscriptDebugServer.h"
#include "Framework/JIT/AngelscriptJITDiffHarness.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ScopeExit.h"
#include "RuntimeJIT/AngelscriptJITConfiguration.h"
#include "RuntimeJIT/AngelscriptJITCoordinator.h"
#include "RuntimeJITMockBackends.h"

#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "as_context.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

#include <atomic>

namespace RuntimeJITDebuggerDeoptTestsPrivate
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

			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.JIT.Mode"))) V->Set(TEXT(""));
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.Backend"))) V->Set(TEXT(""));
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.CompilePolicy"))) V->Set(TEXT(""));
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.HotThreshold"))) V->Set(-1);
			if (IConsoleVariable* V = CM.FindConsoleVariable(TEXT("as.RuntimeJIT.FunctionFilter"))) V->Set(TEXT(""));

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

	static std::atomic<int32> GLineCallbackHits{ 0 };
	static void TestLineCallback(asCContext* Context)
	{
		(void)Context;
		GLineCallbackHits.fetch_add(1);
	}
}

TEST_CASE("AngelscriptRuntimeJIT.DebuggerLineCallbackDeoptsToVMAndResumesJITAfterDetach", "[RuntimeJIT][Debugger]")
{
	using namespace RuntimeJITDebuggerDeoptTestsPrivate;
	using namespace AngelscriptJITDiffHarness;
	FScopedJITCVars Guard;

	// MockA returns (x + 100), whereas the VM script returns (x + 10).
	// This makes JIT vs VM dispatch 100% observable via both return value and ExecuteCalls counter.
	RuntimeJITMockState::GetCountersA().Reset(100);

	const FString ScriptCode = TEXT(
		"int ComputeDeopt(int X)\n"
		"{\n"
		"    int Temp = X + 5;\n"
		"    return Temp + 5;\n"
		"}\n");

	FAngelscriptEngineConfig EngineConfig;
	EngineConfig.bIgnoreProcessCommandLineForJIT = true;
	EngineConfig.JITExecutionModeOverride = EAngelscriptJITExecutionMode::RuntimeOnly;
	FAngelscriptRuntimeJITBackendId MockAId;
	REQUIRE(FAngelscriptRuntimeJITBackendId::TryParse(TEXT("mock-a"), MockAId));
	EngineConfig.RuntimeJITBackendOverride = MockAId;
	EngineConfig.RuntimeJITCompilePolicyOverride = EAngelscriptRuntimeJITCompilePolicy::EagerSync;
	EngineConfig.DebugServerPort = 0;

	TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
	ON_SCOPE_EXIT { Engine->Shutdown(); };

	FAngelscriptEngineStartupRequest Req;
	Req.bHostModulesReady = true;
	Req.bEngineInitialized = true;
	Req.InMemorySources.Add(MakeSource(TEXT("DeoptTest.as"), ScriptCode));
	Req.ScriptPackageName = TEXT("/Script/RuntimeJITDebuggerDeopt");
	Req.bEnableModuleCache = false;
	Req.DebugServerPort = 0;
	Engine->Start(Req);
	INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
	REQUIRE(Engine->IsReady());

	asIScriptFunction* Fn = FindFunction(*Engine, "DeoptTest", "ComputeDeopt");
	REQUIRE(Fn != nullptr);
	REQUIRE(static_cast<asCScriptFunction*>(Fn)->HasJITBinding());

	const bool bPrevCanEver = asCContext::CanEverRunLineCallback;
	const bool bPrevAlways = asCContext::ShouldAlwaysRunLineCallback;
	ON_SCOPE_EXIT
	{
		asCContext::CanEverRunLineCallback = bPrevCanEver;
		asCContext::ShouldAlwaysRunLineCallback = bPrevAlways;
	};

	asIScriptEngine* ScriptEngine = Engine->GetScriptEngine();
	REQUIRE(ScriptEngine != nullptr);

	auto RunWithContext = [&](bool bAttachLineCallback, int32 Arg, int32& OutRet) -> int
	{
		FAngelscriptEngineScope Scope(*Engine);
		asIScriptContext* Ctx = ScriptEngine->CreateContext();
		REQUIRE(Ctx != nullptr);
		ON_SCOPE_EXIT { Ctx->Release(); };

		if (bAttachLineCallback)
		{
			static_cast<asCContext*>(Ctx)->SetLineCallback(&TestLineCallback);
		}
		else
		{
			static_cast<asCContext*>(Ctx)->ClearLineCallback();
		}

		REQUIRE(Ctx->Prepare(Fn) >= 0);
		REQUIRE(Ctx->SetArgDWord(0, static_cast<asDWORD>(Arg)) >= 0);
		const int Status = Ctx->Execute();
		if (Status == asEXECUTION_FINISHED)
		{
			OutRet = static_cast<int32>(Ctx->GetReturnDWord());
		}
		return Status;
	};

	// Phase 1: No debugger attached -> executes via RuntimeJIT entry (returns 5 + 100 = 105)
	asCContext::CanEverRunLineCallback = false;
	asCContext::ShouldAlwaysRunLineCallback = false;
	GLineCallbackHits.store(0);
	int32 Ret1 = 0;
	REQUIRE(RunWithContext(false, 5, Ret1) == asEXECUTION_FINISHED);
	CHECK(Ret1 == 105);
	CHECK(RuntimeJITMockState::GetCountersA().ExecuteCalls.load() == 1);
	CHECK(GLineCallbackHits.load() == 0);

	// Phase 2: Debugger attached (SetLineCallback + CanEverRunLineCallback/ShouldAlwaysRunLineCallback)
	// -> MUST deopt to VM (returns 5 + 10 = 15), NOT call JIT entry, and MUST invoke line callback!
	asCContext::CanEverRunLineCallback = true;
	asCContext::ShouldAlwaysRunLineCallback = true;
	GLineCallbackHits.store(0);
	int32 Ret2 = 0;
	REQUIRE(RunWithContext(true, 5, Ret2) == asEXECUTION_FINISHED);
	CHECK(Ret2 == 15);
	CHECK(RuntimeJITMockState::GetCountersA().ExecuteCalls.load() == 1);
	CHECK(GLineCallbackHits.load() > 0);

	// Phase 3: Debugger detached (ClearLineCallback + CanEverRunLineCallback=false)
	// -> MUST resume RuntimeJIT entry (returns 7 + 100 = 107) and increment ExecuteCalls!
	asCContext::CanEverRunLineCallback = false;
	asCContext::ShouldAlwaysRunLineCallback = false;
	GLineCallbackHits.store(0);
	int32 Ret3 = 0;
	REQUIRE(RunWithContext(false, 7, Ret3) == asEXECUTION_FINISHED);
	CHECK(Ret3 == 107);
	CHECK(RuntimeJITMockState::GetCountersA().ExecuteCalls.load() == 2);
	CHECK(GLineCallbackHits.load() == 0);
}

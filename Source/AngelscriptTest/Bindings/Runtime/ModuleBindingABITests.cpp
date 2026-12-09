#include "CoreMinimal.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

#include "Bindings/Fixtures/ModuleBindingTestFixtures.h"
#include "Binds/AngelscriptModuleBindingABI.h"
#include "Core/AngelscriptEngine.h"
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"
#include "RuntimeJIT/AngelscriptJITConfiguration.h"
#include "RuntimeJIT/AngelscriptRuntimeJITBackendRegistry.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

namespace ModuleBindingABITestsPrivate
{
	static int32 CompileAndExecuteWithConfig(
		const char* ScriptSource,
		const char* EntryName,
		const FAngelscriptEngineConfig& EngineConfig,
		FString& OutDiag)
	{
		OutDiag.Reset();
		const AngelscriptBindingABI::FModuleBindingTable* TestTable = AngelscriptModuleBindingTestFixtures::GetTestModuleBindingTable();
		Angelscript_RegisterModuleBindingTableForTesting(TestTable);
		ON_SCOPE_EXIT { Angelscript_UnregisterModuleBindingTableForTesting(TestTable); };

		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.ScriptPackageName = FString::Printf(
			TEXT("/Script/AngelscriptModBindABI_%s"),
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
		Request.bEnableModuleCache = false;

		FAngelscriptInMemorySource MemSource;
		MemSource.VirtualPath = TEXT("ModuleBindingABITest.as");
		const int32 Len = FCStringAnsi::Strlen(ScriptSource);
		MemSource.SourceBytes.Append(reinterpret_cast<const uint8*>(ScriptSource), Len);
		Request.InMemorySources.Add(MoveTemp(MemSource));

		FAngelscriptEngine Runtime(EngineConfig, FAngelscriptEngineDependencies{});
		Runtime.Start(Request);
		ON_SCOPE_EXIT { Runtime.Stop(); };

		if (!Runtime.IsReady())
		{
			OutDiag = Runtime.GetDiagnostic();
			return -100;
		}

		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		asIScriptFunction* EntryFn = nullptr;
		for (asUINT i = 0; i < ScriptEngine->GetModuleCount(); ++i)
		{
			if (asIScriptModule* Mod = ScriptEngine->GetModuleByIndex(i))
			{
				if (asIScriptFunction* Fn = Mod->GetFunctionByName(EntryName))
				{
					EntryFn = Fn;
					break;
				}
			}
		}
		if (EntryFn == nullptr)
		{
			OutDiag = FString::Printf(TEXT("Entry function '%s' not found"), UTF8_TO_TCHAR(EntryName));
			return -101;
		}

		FAngelscriptEngineScope Scope(Runtime);
		asIScriptContext* Ctx = ScriptEngine->CreateContext();
		ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
		if (Ctx->Prepare(EntryFn) < 0)
		{
			OutDiag = TEXT("Context Prepare failed");
			return -102;
		}
		const int Status = Ctx->Execute();
		if (Status != asEXECUTION_FINISHED)
		{
			const char* Exc = Ctx->GetExceptionString();
			OutDiag = Exc ? UTF8_TO_TCHAR(Exc) : FString::Printf(TEXT("Status=%d"), Status);
			return -103;
		}
		return static_cast<int32>(Ctx->GetReturnDWord());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FModuleBindingSoADirectForwardingABITest,
	"Angelscript.UnitTest.Bindings.ModuleBinding.SoADirectForwardingABI",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FModuleBindingSoADirectForwardingABITest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const AngelscriptBindingABI::FModuleBindingTable* Table = AngelscriptModuleBindingTestFixtures::GetTestModuleBindingTable();
	TestEqual(TEXT("Table magic matches ASMB"), Table->Magic, AngelscriptBindingABI::TableMagic);
	TestEqual(TEXT("Table ABI version matches v2"), Table->Version, AngelscriptBindingABI::AbiVersion);
	TestTrue(TEXT("Table exposes GStringPool"), Table->StringPool != nullptr && Table->StringPoolSize > 0u);
	TestTrue(TEXT("Table exposes paired GFuncPtrs/GFuncCallers/GFuncMeta"),
		Table->FuncPtrs != nullptr && Table->FuncCallers != nullptr && Table->FuncMeta != nullptr && Table->FuncCount > 0u);

	const char* Script = R"(
int VerifyDirectForwardingABI()
{
	// 1. Direct integer forwarding
	if (FModBindService::AddInts(19, 23) != 42) return 1;

	// 2. Mixed float32 + float64 + const FVector& + mutating int32&
	FVector Offset(2.5, 3.5, 7.0);
	int32 Delta = 10;
	float64 Mixed = FModBindService::MixNumbers(1.5f, 4.0, Offset, Delta);
	if (Mixed != 11.5) return 2;
	if (Delta != 17) return 3;

	// 3. const FString& params + by-value FString return (zero leak)
	FString Joined = FModBindService::ConcatStrings("Alpha", "Beta");
	if (Joined != "Alpha:Beta") return 4;

	// 4. Same-name same-arity overloads
	FModBindUniqueHandle H;
	if (H.OverloadedTag(FName("Hero")) != 100) return 5;
	if (H.OverloadedTag(21) != 42) return 6;

	// 5. Root global function, namespaced function, addressable globals & constexpr getter
	if (!ModBind_IsReady()) return 7;
	if (GFixtureGlobalCounter != 123456789) return 8;
	if (ModBindConfig::MaxSlots != 64) return 9;
	if (ModBindConfig::GetMaxRetries() != 7) return 10;
	if (ModBindMath::ClampF32(99.0f, 0.0f, 10.0f) != 10.0f) return 11;

	// 6. WITH_UHT_BINDING macro matches C++ compile-time mode
	int32 ScriptMacro = 0;
#if WITH_UHT_BINDING
	ScriptMacro = 1;
#endif
	if (ScriptMacro != 1) return 12;

	// 7. UHT-generated FInputActionValue ctor & operators (+=, *=) when hand-written mirrors are guarded out
	FInputActionValue ValA(2.0f);
	FInputActionValue ValB(3.0f);
	ValA += ValB;
	ValA *= 4.0f;
	if (ValA.GetAxis1D() != 20.0f) return 13;

	// 8. Opt-in SlateCore fallback & manual adapters (FVector2D/GetTopLeft/GetDesiredSize) remain intact
	FMargin TestMargin(1.0f, 2.0f, 3.0f, 4.0f);
	if (TestMargin.GetTotalSpaceAlongHorizontal() != 4.0f) return 14;
	FMargin VecMargin(FVector2D(5.0, 6.0));
	if (VecMargin.GetTopLeft().X != 5.0 || VecMargin.GetDesiredSize().Y != 12.0) return 15;

	// 9. UUserWidget::GetPaletteCategory() remains const-correct in AngelScript
	const UUserWidget WidgetRef = nullptr;
	if (WidgetRef != nullptr)
	{
		FText Category = WidgetRef.GetPaletteCategory();
		if (Category.IsEmpty()) return 16;
	}

	return 0;
}
)";

	// 1. VMOnly execution
	FAngelscriptEngineConfig VMConfig;
	VMConfig.bIgnoreProcessCommandLineForJIT = true;
	VMConfig.JITExecutionModeOverride = EAngelscriptJITExecutionMode::VMOnly;
	FString Diag;
	const int32 VMRet = ModuleBindingABITestsPrivate::CompileAndExecuteWithConfig(Script, "VerifyDirectForwardingABI", VMConfig, Diag);
	TestEqual(FString::Printf(TEXT("VMOnly direct forwarding ABI return (%s)"), *Diag), VMRet, 0);

	// 1b. Per-module runtime binding query matches WITH_UHT_ENGINE_BINDING
#if WITH_UHT_ENGINE_BINDING
	TestTrue(TEXT("Engine module binding table loaded"), GAngelscriptHasLoadedModuleBinding("Engine"));
	TestTrue(TEXT("UMG module binding table loaded"), GAngelscriptHasLoadedModuleBinding("UMG"));
	TestTrue(TEXT("EnhancedInput module binding table loaded"), GAngelscriptHasLoadedModuleBinding("EnhancedInput"));
#endif
	TestFalse(TEXT("Unknown module reports not loaded"), GAngelscriptHasLoadedModuleBinding("NonExistentModuleXYZ"));

	// 1c. Dynamic test-table registration immediately refreshes GAngelscriptHasLoadedModuleBinding
	{
		const AngelscriptBindingABI::FModuleBindingTable* DynTestTable = AngelscriptModuleBindingTestFixtures::GetTestModuleBindingTable();
		const char* DynModName = DynTestTable->StringPool + DynTestTable->ModuleNameOffset;
		TestFalse(TEXT("Test table module not reported before registration"), GAngelscriptHasLoadedModuleBinding(DynModName));
		Angelscript_RegisterModuleBindingTableForTesting(DynTestTable);
		const bool bLoadedImmediately = GAngelscriptHasLoadedModuleBinding(DynModName);
		Angelscript_UnregisterModuleBindingTableForTesting(DynTestTable);
		const bool bUnloadedAfterUnregister = !GAngelscriptHasLoadedModuleBinding(DynModName);
		TestTrue(TEXT("Test table module reported immediately after RegisterForTesting"), bLoadedImmediately);
		TestTrue(TEXT("Test table module cleared after UnregisterForTesting"), bUnloadedAfterUnregister);
	}

	// 2. RuntimeJIT execution across every discovered available backend (LLVMJIT, MIRJIT)
	const TArray<FAngelscriptRuntimeJITDiscoveredBackend> Backends = FAngelscriptRuntimeJITBackendRegistry::DiscoverAll();
	bool bAllOk = (VMRet == 0);
	for (const FAngelscriptRuntimeJITDiscoveredBackend& Backend : Backends)
	{
		if (!Backend.bAvailable || !Backend.bMetadataValid)
		{
			continue;
		}
		FAngelscriptEngineConfig JitConfig;
		JitConfig.bIgnoreProcessCommandLineForJIT = true;
		JitConfig.JITExecutionModeOverride = EAngelscriptJITExecutionMode::RuntimeOnly;
		JitConfig.RuntimeJITBackendOverride = Backend.Metadata.BackendId;
		JitConfig.RuntimeJITCompilePolicyOverride = EAngelscriptRuntimeJITCompilePolicy::EagerSync;

		FString JitDiag;
		const int32 JitRet = ModuleBindingABITestsPrivate::CompileAndExecuteWithConfig(Script, "VerifyDirectForwardingABI", JitConfig, JitDiag);
		TestEqual(FString::Printf(TEXT("RuntimeJIT[%s] direct forwarding ABI return (%s)"), *Backend.Metadata.DisplayName, *JitDiag), JitRet, 0);
		bAllOk = bAllOk && (JitRet == 0);
	}
	return bAllOk;
}

#endif // WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

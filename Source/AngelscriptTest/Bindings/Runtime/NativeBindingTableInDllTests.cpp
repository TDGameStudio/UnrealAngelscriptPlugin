#include "CoreMinimal.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

#include "Bindings/Fixtures/ModuleBindingTestFixtures.h"
#include "Binds/AngelscriptModuleBindingABI.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"
#include "RuntimeUhtCoverageTestTypes.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FModuleBindingInDllRuntimeTest,
	"Angelscript.UnitTest.Bindings.ModuleBinding.InDllAndFixtureCalls",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FModuleBindingInDllRuntimeTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const AngelscriptBindingABI::FModuleBindingTable* TestTable = AngelscriptModuleBindingTestFixtures::GetTestModuleBindingTable();
	Angelscript_RegisterModuleBindingTableForTesting(TestTable);
	ON_SCOPE_EXIT { Angelscript_UnregisterModuleBindingTableForTesting(TestTable); };

	const char* Script = R"(
int VerifyModuleBindingRuntimeCalls()
{
#if WITH_UHT_BINDING
	if (FModBindService::AddInts(7, 8) != 15) return 1;
	FModBindSimdVec4 V(1.0f, 2.0f, 3.0f, 4.0f);
	V.ScaleBy(2.0f);
	if (V.Z != 6.0f) return 2;
	// Call a real UHT-generated direct-forwarding UFUNCTION compiled inside UnrealEditor-AngelscriptTestTypes.dll
	UObject Obj = GetTransientPackage();
	int32 RealDllRet = UAngelscriptUhtCoverageTestLibrary::SafeDuringConstruction(Obj);
	if (RealDllRet == -999999) return 3;
	return 42;
#else
	return 99;
#endif
}
)";

	FAngelscriptEngineStartupRequest Request;
	Request.bHostModulesReady = true;
	Request.bEngineInitialized = true;
	Request.ScriptPackageName = FString::Printf(
		TEXT("/Script/AngelscriptInDllTest_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	Request.bEnableModuleCache = false;

	FAngelscriptInMemorySource MemSource;
	MemSource.VirtualPath = TEXT("ModuleBindingInDllTest.as");
	const int32 Len = FCStringAnsi::Strlen(Script);
	MemSource.SourceBytes.Append(reinterpret_cast<const uint8*>(Script), Len);
	Request.InMemorySources.Add(MoveTemp(MemSource));

	FAngelscriptEngine Runtime;
	Runtime.Start(Request);
	ON_SCOPE_EXIT { Runtime.Stop(); };

	TestTrue(FString::Printf(TEXT("Runtime ready (%s)"), *Runtime.GetDiagnostic()), Runtime.IsReady());
	if (!Runtime.IsReady())
	{
		return false;
	}

	TestTrue(TEXT("Module bindings should be detected at runtime"), GAngelscriptHasLoadedModuleBindings());
	const int32 TablesWithFixture = Angelscript_GetDiscoveredModuleBindingTableCount();
	TestTrue(TEXT("Discovered real in-DLL AngelscriptTestTypes table plus fixture table"), TablesWithFixture >= 2);
	if (const FAngelscriptBindState* BindState = Runtime.GetBindState())
	{
		const TMap<FString, FAngelscriptFunctionBinding>* LibMap =
			BindState->ClassFunctionBindings.Find(UAngelscriptUhtCoverageTestLibrary::StaticClass());
		const FAngelscriptFunctionBinding* SafeFn = LibMap ? LibMap->Find(TEXT("SafeDuringConstruction")) : nullptr;
		TestNotNull(TEXT("Real in-DLL AngelscriptTestTypes UFUNCTION injected into ClassFunctionBindings"), SafeFn);
		if (SafeFn != nullptr)
		{
			TestFalse(TEXT("Real in-DLL AngelscriptTestTypes UFUNCTION uses direct native call"), SafeFn->bReflectiveFallbackBound);
		}
	}

	asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
	asIScriptFunction* EntryFn = nullptr;
	for (asUINT i = 0; i < ScriptEngine->GetModuleCount(); ++i)
	{
		if (asIScriptModule* Mod = ScriptEngine->GetModuleByIndex(i))
		{
			if (asIScriptFunction* Fn = Mod->GetFunctionByName("VerifyModuleBindingRuntimeCalls"))
			{
				EntryFn = Fn;
				break;
			}
		}
	}
	TestNotNull(TEXT("Entry function found"), EntryFn);
	if (EntryFn == nullptr)
	{
		return false;
	}

	FAngelscriptEngineScope Scope(Runtime);
	asIScriptContext* Ctx = ScriptEngine->CreateContext();
	ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
	TestEqual(TEXT("Prepare"), Ctx->Prepare(EntryFn), 0);
	const int Status = Ctx->Execute();
	TestEqual(TEXT("Execute status"), Status, static_cast<int>(asEXECUTION_FINISHED));
	const int32 RetVal = static_cast<int32>(Ctx->GetReturnDWord());
	TestEqual(TEXT("VerifyModuleBindingRuntimeCalls return code"), RetVal, 42);
	Angelscript_UnregisterModuleBindingTableForTesting(TestTable);
	TestEqual(TEXT("Unregistering test table prunes cached count cleanly"),
		Angelscript_GetDiscoveredModuleBindingTableCount(), TablesWithFixture - 1);
	return RetVal == 42;
}

#endif // WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

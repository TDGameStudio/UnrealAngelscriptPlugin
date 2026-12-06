#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

#include "Core/AngelscriptEngine.h"
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNativeBindingTableInDllEngineNonApiTest,
	"Angelscript.UnitTest.Bindings.NativeBindingTable.EngineNonApiInDllCall",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNativeBindingTableInDllEngineNonApiTest::RunTest(const FString& Parameters)
{
	const char* Script = R"(
int VerifyInDllNonApiEngineCalls()
{
#if NATIVE_INTERNAL_API
	UGameUserSettings Settings = NewObject(nullptr, UGameUserSettings::StaticClass());
	if (Settings == nullptr) return 1;
	int32 MaxSlots = Settings.GetMaxNumWindowPositionSaveSlots();
	if (MaxSlots <= 0) return 2;

	UForceFeedbackEffect Effect = NewObject(nullptr, UForceFeedbackEffect::StaticClass());
	if (Effect == nullptr) return 3;
	if (Effect.GetDuration() < 0.0f) return 4;
	if (Effect.GetTotalDevicePropertyDuration() < 0.0f) return 5;

	FClangPilotInternalMetrics M = FClangPilotInternalService::MakeMetrics(3, 4.0);
	M.AddSample(2);
	if (M.ComputeWeighted(1.0) != 21.0) return 6;

	FEdge E;
	E.Count = 42;
	if (E.Count != 42) return 7;
	return 0;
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
	MemSource.VirtualPath = TEXT("NativeBindingTableInDllTest.as");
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

	asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
	asIScriptFunction* EntryFn = nullptr;
	for (asUINT i = 0; i < ScriptEngine->GetModuleCount(); ++i)
	{
		if (asIScriptModule* Mod = ScriptEngine->GetModuleByIndex(i))
		{
			if (asIScriptFunction* Fn = Mod->GetFunctionByName("VerifyInDllNonApiEngineCalls"))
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
	TestEqual(TEXT("VerifyInDllNonApiEngineCalls return code"), RetVal, 0);
	return RetVal == 0;
}

#endif // WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

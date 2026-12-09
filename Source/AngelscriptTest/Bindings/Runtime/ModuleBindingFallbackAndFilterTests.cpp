#include "CoreMinimal.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

#include "Binds/AngelscriptModuleBindingABI.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FModuleBindingFallbackAndConfigTests,
	"Angelscript.UnitTest.Bindings.ModuleBinding.ReflectionFallbackAndBaselineConfig",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FModuleBindingFallbackAndConfigTests::RunTest(const FString& Parameters)
{
	(void)Parameters;

	// 1. Verify plugin baseline configs exist and legacy NativeBindingExcludes.txt is deleted
	const FString PluginConfigDir = FPaths::Combine(FPaths::ProjectPluginsDir(), TEXT("Angelscript/Config"));
	TestFalse(TEXT("Legacy NativeBindingExcludes.txt must be deleted"),
		FPaths::FileExists(FPaths::Combine(PluginConfigDir, TEXT("NativeBindingExcludes.txt"))));
	TestTrue(TEXT("Plugin DefaultAngelscriptCompileOptions.ini must exist"),
		FPaths::FileExists(FPaths::Combine(PluginConfigDir, TEXT("DefaultAngelscriptCompileOptions.ini"))));

	FString BindingsIni;
	const FString BindingsIniPath = FPaths::Combine(PluginConfigDir, TEXT("DefaultAngelscriptBindings.ini"));
	TestTrue(TEXT("Plugin DefaultAngelscriptBindings.ini must exist and load"),
		FFileHelper::LoadFileToString(BindingsIni, *BindingsIniPath));
	TestTrue(TEXT("Baseline includes Engine module"), BindingsIni.Contains(TEXT("+BindingModules=Engine")));
	TestTrue(TEXT("Baseline migrates UE 5.8 LNK2019 orphans"), BindingsIni.Contains(TEXT("ULevel::ResetNavList")));
	TestTrue(TEXT("Baseline marks UnrealEd as EditorOnly"), BindingsIni.Contains(TEXT("[AngelscriptBindings.Module.UnrealEd]")));

	// 2. Verify zero-placeholder Reflection fallback works seamlessly when no Engine table is loaded
	const char* Script = R"(
int VerifyReflectionFallbackWorks()
{
	// Standard UFUNCTION calls must work via Reflection fallback even without pre-populated ClassFunctionBindings
	UClass ActorCls = AActor::StaticClass();
	if (ActorCls == nullptr) return 1;
	UGameUserSettings Settings = NewObject(nullptr, UGameUserSettings::StaticClass());
	if (Settings == nullptr) return 2;
	Settings.SetVSyncEnabled(true);
	if (!Settings.IsVSyncEnabled()) return 3;
	return 0;
}
)";

	FAngelscriptEngineStartupRequest Request;
	Request.bHostModulesReady = true;
	Request.bEngineInitialized = true;
	Request.ScriptPackageName = FString::Printf(
		TEXT("/Script/AngelscriptModBindFallback_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	Request.bEnableModuleCache = false;

	FAngelscriptInMemorySource MemSource;
	MemSource.VirtualPath = TEXT("ModuleBindingFallbackTest.as");
	MemSource.SourceBytes.Append(reinterpret_cast<const uint8*>(Script), FCStringAnsi::Strlen(Script));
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
			if (asIScriptFunction* Fn = Mod->GetFunctionByName("VerifyReflectionFallbackWorks"))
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
	TestEqual(TEXT("Reflection fallback script return"), static_cast<int32>(Ctx->GetReturnDWord()), 0);
	return true;
}

#endif // WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

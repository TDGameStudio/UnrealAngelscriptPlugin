#include "frontend/Unreal/AngelscriptFrontendContext.h"

#include "AngelscriptSettings.h"
#include "FunctionBinding/NativeBindingTableBridge.h"

FAngelscriptPreprocessorContext FAngelscriptPreprocessorContext::CreateFromEngine(FAngelscriptEngine& InEngine)
{
	FAngelscriptPreprocessorContext Context;
	const bool bUseEditor = InEngine.bUseEditorScripts;
	Context.PreprocessorFlags.Add(TEXT("EDITOR"), bUseEditor);
	Context.PreprocessorFlags.Add(TEXT("EDITORONLY_DATA"), WITH_EDITORONLY_DATA && ((!IsRunningGame() && !IsRunningDedicatedServer()) || bUseEditor));
	Context.PreprocessorFlags.Add(TEXT("COOK_COMMANDLET"), IsRunningCookCommandlet());
	Context.PreprocessorFlags.Add(TEXT("RELEASE"), UE_BUILD_SHIPPING || UE_BUILD_TEST);
	Context.PreprocessorFlags.Add(TEXT("TEST"), !UE_BUILD_SHIPPING);
#if !UE_BUILD_SHIPPING
	Context.PreprocessorFlags.Add(TEXT("WITH_ENGINE_NATIVE_API"), GAngelscriptHasLoadedEngineNativeBindingTables());
#else
	Context.PreprocessorFlags.Add(TEXT("WITH_ENGINE_NATIVE_API"), false);
#endif
	Context.PreprocessorFlags.Add(TEXT("WITH_SERVER_CODE"), WITH_SERVER_CODE);

	const UAngelscriptSettings* AngelscriptSettings = InEngine.ConfigSettings != nullptr
		? InEngine.ConfigSettings
		: GetDefault<UAngelscriptSettings>();

	for (const FString& Flag : AngelscriptSettings->PreprocessorFlags)
	{
		Context.PreprocessorFlags.Add(Flag, true);
	}

	Context.bDefaultFunctionBlueprintCallable = AngelscriptSettings->bDefaultFunctionBlueprintCallable;
	Context.DefaultPropertyEditSpecifier = AngelscriptSettings->DefaultPropertyEditSpecifier;
	Context.DefaultPropertyEditSpecifierForStructs = AngelscriptSettings->DefaultPropertyEditSpecifierForStructs;
	Context.DefaultPropertyBlueprintSpecifier = AngelscriptSettings->DefaultPropertyBlueprintSpecifier;
	Context.StaticClassDeprecation = AngelscriptSettings->StaticClassDeprecation;
	Context.bScriptFloatIsFloat64 = AngelscriptSettings->bScriptFloatIsFloat64;

	if (InEngine.bOverrideTargetPreprocessorFlags)
	{
		Context.PreprocessorFlags.Add(TEXT("EDITOR"), InEngine.bTargetEditor);
		Context.PreprocessorFlags.Add(TEXT("EDITORONLY_DATA"), InEngine.bTargetEditorOnlyData);
		Context.PreprocessorFlags.Add(TEXT("RELEASE"), InEngine.bTargetRelease);
		Context.PreprocessorFlags.Add(TEXT("TEST"), InEngine.bTargetTest);
	}

	Context.TypeDatabase = InEngine.GetTypeDatabase();
	Context.ClassLookup = [&InEngine](const FString& ClassName, TSharedPtr<FAngelscriptModuleDesc>* OutModule)
	{
		return InEngine.GetClass(ClassName, OutModule);
	};
	Context.DiagnosticSink = [&InEngine](const FString& Filename, const FAngelscriptEngine::FDiagnostic& Diagnostic)
	{
		InEngine.ScriptCompileError(Filename, Diagnostic);
	};
	return Context;
}

FAngelscriptPreprocessorContext FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext()
{
	FAngelscriptPreprocessorContext Context;
	Context.PreprocessorFlags.Add(TEXT("EDITOR"), FAngelscriptEngine::ShouldUseEditorScriptsForCurrentContext());
	Context.PreprocessorFlags.Add(TEXT("EDITORONLY_DATA"), WITH_EDITORONLY_DATA && ((!IsRunningGame() && !IsRunningDedicatedServer()) || FAngelscriptEngine::ShouldUseEditorScriptsForCurrentContext()));
	Context.PreprocessorFlags.Add(TEXT("COOK_COMMANDLET"), IsRunningCookCommandlet());
	Context.PreprocessorFlags.Add(TEXT("RELEASE"), UE_BUILD_SHIPPING || UE_BUILD_TEST);
	Context.PreprocessorFlags.Add(TEXT("TEST"), !UE_BUILD_SHIPPING);
#if !UE_BUILD_SHIPPING
	Context.PreprocessorFlags.Add(TEXT("WITH_ENGINE_NATIVE_API"), GAngelscriptHasLoadedEngineNativeBindingTables());
#else
	Context.PreprocessorFlags.Add(TEXT("WITH_ENGINE_NATIVE_API"), false);
#endif
	Context.PreprocessorFlags.Add(TEXT("WITH_SERVER_CODE"), WITH_SERVER_CODE);

	const UAngelscriptSettings* AngelscriptSettings = GetDefault<UAngelscriptSettings>();
	if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
	{
		if (CurrentEngine->ConfigSettings != nullptr)
		{
			AngelscriptSettings = CurrentEngine->ConfigSettings;
		}
	}

	for (auto& Flag : AngelscriptSettings->PreprocessorFlags)
	{
		Context.PreprocessorFlags.Add(Flag, true);
	}

	Context.bDefaultFunctionBlueprintCallable = AngelscriptSettings->bDefaultFunctionBlueprintCallable;
	Context.DefaultPropertyEditSpecifier = AngelscriptSettings->DefaultPropertyEditSpecifier;
	Context.DefaultPropertyEditSpecifierForStructs = AngelscriptSettings->DefaultPropertyEditSpecifierForStructs;
	Context.DefaultPropertyBlueprintSpecifier = AngelscriptSettings->DefaultPropertyBlueprintSpecifier;
	Context.StaticClassDeprecation = AngelscriptSettings->StaticClassDeprecation;
	Context.bScriptFloatIsFloat64 = AngelscriptSettings->bScriptFloatIsFloat64;

#if WITH_EDITOR
	if (FAngelscriptEngine::IsSimulatingCookedForCurrentContext())
	{
		Context.PreprocessorFlags.Add(TEXT("EDITOR"), false);
		Context.PreprocessorFlags.Add(TEXT("EDITORONLY_DATA"), false);
		Context.PreprocessorFlags.Add(TEXT("RELEASE"), true);
		Context.PreprocessorFlags.Add(TEXT("TEST"), false);
	}

	if (FAngelscriptEngine::IsForcingPreprocessEditorCodeForCurrentContext())
	{
		Context.PreprocessorFlags.Add(TEXT("EDITOR"), true);
		Context.PreprocessorFlags.Add(TEXT("EDITORONLY_DATA"), true);
	}
#endif

	if (FAngelscriptEngine* CurrentEngine =
		FAngelscriptEngine::TryGetCurrentEngine();
		CurrentEngine != nullptr
		&& CurrentEngine->bOverrideTargetPreprocessorFlags)
	{
		Context.PreprocessorFlags.Add(
			TEXT("EDITOR"), CurrentEngine->bTargetEditor);
		Context.PreprocessorFlags.Add(
			TEXT("EDITORONLY_DATA"), CurrentEngine->bTargetEditorOnlyData);
		Context.PreprocessorFlags.Add(
			TEXT("RELEASE"), CurrentEngine->bTargetRelease);
		Context.PreprocessorFlags.Add(
			TEXT("TEST"), CurrentEngine->bTargetTest);
	}

	return Context;
}

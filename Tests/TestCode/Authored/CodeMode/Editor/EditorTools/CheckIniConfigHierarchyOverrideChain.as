/**
 * @version v1
 * @summary Traces key overrides across BaseEngine.ini, DefaultEngine.ini, and WindowsEngine.ini via GConfig to expose unintended platform overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-ini-config-hierarchy-override-chain
 */
/**
 * @begin check-ini-config-hierarchy-override-chain
 * @summary Compares selected rendering and streaming config keys across Base, Default, and Windows INI layers to highlight override chains.
 * @topic CodeMode
 */
FString Section = "SystemSettings";
TArray<FString> Keys;
Keys.Add("r.Streaming.PoolSize");
Keys.Add("r.Shadow.Virtual.Enable");
Keys.Add("r.Nanite.MaxPixelsPerEdge");
Keys.Add("r.Lumen.Reflections.Allow");

FJsonArray Chains;
int32 PlatformOverrideCount = 0;

for (int32 Index = 0; Index < Keys.Num(); ++Index)
{
	FString Key = Keys[Index];
	FString BaseVal = "";
	FString DefaultVal = "";
	FString WindowsVal = "";

	bool bInBase = Config::GetString(Section, Key, BaseVal, "BaseEngine.ini");
	bool bInDefault = Config::GetString(Section, Key, DefaultVal, "DefaultEngine.ini");
	bool bInWindows = Config::GetString(Section, Key, WindowsVal, "WindowsEngine.ini");

	bool bPlatformOverridesProject = bInWindows && bInDefault && WindowsVal != DefaultVal;
	if (bPlatformOverridesProject)
	{
		PlatformOverrideCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "WindowsEngine.ini overrides DefaultEngine.ini for {}: {} -> {}.", Key, DefaultVal, WindowsVal);
	}

	FJsonObject Entry;
	Entry.SetStringField("key", Key);
	Entry.SetStringField("baseEngine", bInBase ? BaseVal : "<unset>");
	Entry.SetStringField("defaultEngine", bInDefault ? DefaultVal : "<unset>");
	Entry.SetStringField("windowsEngine", bInWindows ? WindowsVal : "<unset>");
	Entry.SetBoolField("platformOverridesDefault", bPlatformOverridesProject);
	Chains.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("tracedKeyCount", Keys.Num());
Report.SetNumberField("platformOverrideCount", PlatformOverrideCount);
Report.SetArrayField("overrideChains", Chains);

UE_LOGFMT(LogAngelscript, Log, "Traced {} INI hierarchy keys across Base/Default/Windows layers ({} platform overrides).", Keys.Num(), PlatformOverrideCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

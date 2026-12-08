/**
 * @version v1
 * @summary Audits ULiveCodingSettings for enabled state, startup mode, and precompiled header caching compliance with team C++ iteration guidelines.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * verify-editor-live-coding-and-hot-reload-prefs
 */
/**
 * @begin verify-editor-live-coding-and-hot-reload-prefs
 * @summary Inspects ULiveCodingSettings CDO fields and active Live Coding module status to verify workstation C++ patching defaults.
 * @topic CodeMode
 */
UObject LiveCodingCdo = Reflection::FindDefaultObjectByClassPath("/Script/LiveCoding.LiveCodingSettings");
if (LiveCodingCdo == nullptr)
{
	Throw("ULiveCodingSettings class is not loaded in this editor build.");
}

FString EnabledStr;
FString StartupStr;
FString PreloadNamedStr;
FString EnableReinstancingStr;

CodeMode::Reflection::GetPropertyText(LiveCodingCdo, "bEnabled", EnabledStr);
CodeMode::Reflection::GetPropertyText(LiveCodingCdo, "Startup", StartupStr);
CodeMode::Reflection::GetPropertyText(LiveCodingCdo, "bPreloadNamedModules", PreloadNamedStr);
CodeMode::Reflection::GetPropertyText(LiveCodingCdo, "bEnableReinstancing", EnableReinstancingStr);

bool bEnabled = EnabledStr == "True";
bool bReinstancing = EnableReinstancingStr == "True";

FJsonArray Warnings;
if (!bEnabled)
{
	Warnings.AddString("Live Coding is disabled; legacy Hot Reload is discouraged in UE5.");
}
if (StartupStr != "Automatic" && StartupStr != "AutomaticButHidden")
{
	Warnings.AddString(FString::Format("Unexpected Live Coding startup mode '{}' (expected Automatic or AutomaticButHidden).", StartupStr));
}
if (!bReinstancing)
{
	Warnings.AddString("Live Coding reinstancing is disabled; UPROPERTY/UFUNCTION layout changes will not refresh CDOs.");
}

bool bCompliant = Warnings.Num() == 0;
FJsonObject Report;
Report.SetBoolField("liveCodingCompliant", bCompliant);
Report.SetBoolField("liveCodingEnabled", bEnabled);
Report.SetStringField("startupMode", StartupStr);
Report.SetStringField("preloadNamedModules", PreloadNamedStr);
Report.SetBoolField("reinstancingEnabled", bReinstancing);
Report.SetNumberField("warningCount", Warnings.Num());
Report.SetArrayField("warnings", Warnings);

if (!bCompliant)
{
	UE_LOGFMT(LogAngelscript, Warning, "Live Coding preference audit raised {} workstation warnings.", Warnings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Live Coding preferences match team baseline (startup={}, reinstancing=True).", StartupStr);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

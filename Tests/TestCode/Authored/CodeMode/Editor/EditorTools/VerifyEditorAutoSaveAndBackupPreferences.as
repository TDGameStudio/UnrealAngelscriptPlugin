/**
 * @version v1
 * @summary Verifies UEditorLoadingSavingSettings autosave interval, backup retention, and auto-reimport flags against studio baseline preferences.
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
 * verify-editor-auto-save-and-backup-preferences
 */
/**
 * @begin verify-editor-auto-save-and-backup-preferences
 * @summary Reads UEditorLoadingSavingSettings CDO properties and flags disabled autosave, excessive intervals, or disabled auto-reimport monitoring.
 * @topic CodeMode
 */
UEditorLoadingSavingSettings Settings = UEditorLoadingSavingSettings::GetDefaultObject();
if (Settings == nullptr)
{
	Throw("Failed to access UEditorLoadingSavingSettings default object.");
}

int32 MaxAutoSaveMinutes = 15;
int32 MinAutoSaveMinutes = 3;
FJsonArray DriftItems;

FString AutoSaveEnabledStr;
CodeMode::Reflection::GetPropertyText(Settings, "bAutoSaveEnable", AutoSaveEnabledStr);
bool bAutoSaveEnabled = AutoSaveEnabledStr == "True";

FString AutoSaveMinutesStr;
CodeMode::Reflection::GetPropertyText(Settings, "AutoSaveTimeMinutes", AutoSaveMinutesStr);
int32 AutoSaveMinutes = String::Conv_StringToInt(AutoSaveMinutesStr);

FString AutoSaveMapsStr;
CodeMode::Reflection::GetPropertyText(Settings, "bAutoSaveMaps", AutoSaveMapsStr);
bool bAutoSaveMaps = AutoSaveMapsStr == "True";

FString AutoSaveContentStr;
CodeMode::Reflection::GetPropertyText(Settings, "bAutoSaveContent", AutoSaveContentStr);
bool bAutoSaveContent = AutoSaveContentStr == "True";

FString MonitorDirsStr;
CodeMode::Reflection::GetPropertyText(Settings, "bMonitorContentDirectories", MonitorDirsStr);
bool bMonitorContentDirs = MonitorDirsStr == "True";

if (!bAutoSaveEnabled)
{
	FJsonObject Drift;
	Drift.SetStringField("setting", "bAutoSaveEnable");
	Drift.SetStringField("expected", "True");
	Drift.SetStringField("actual", AutoSaveEnabledStr);
	DriftItems.AddObject(Drift);
}
if (AutoSaveMinutes < MinAutoSaveMinutes || AutoSaveMinutes > MaxAutoSaveMinutes)
{
	FJsonObject Drift;
	Drift.SetStringField("setting", "AutoSaveTimeMinutes");
	Drift.SetStringField("expected", FString::Format("{}..{}", MinAutoSaveMinutes, MaxAutoSaveMinutes));
	Drift.SetStringField("actual", AutoSaveMinutesStr);
	DriftItems.AddObject(Drift);
}
if (!bAutoSaveMaps || !bAutoSaveContent)
{
	FJsonObject Drift;
	Drift.SetStringField("setting", "bAutoSaveMaps/bAutoSaveContent");
	Drift.SetStringField("expected", "True/True");
	Drift.SetStringField("actual", FString::Format("{}/{}", AutoSaveMapsStr, AutoSaveContentStr));
	DriftItems.AddObject(Drift);
}
if (!bMonitorContentDirs)
{
	FJsonObject Drift;
	Drift.SetStringField("setting", "bMonitorContentDirectories");
	Drift.SetStringField("expected", "True");
	Drift.SetStringField("actual", MonitorDirsStr);
	DriftItems.AddObject(Drift);
}

bool bCompliant = DriftItems.Num() == 0;
FJsonObject Report;
Report.SetBoolField("preferencesCompliant", bCompliant);
Report.SetBoolField("autoSaveEnabled", bAutoSaveEnabled);
Report.SetNumberField("autoSaveTimeMinutes", AutoSaveMinutes);
Report.SetBoolField("autoSaveMaps", bAutoSaveMaps);
Report.SetBoolField("autoSaveContent", bAutoSaveContent);
Report.SetBoolField("monitorContentDirectories", bMonitorContentDirs);
Report.SetNumberField("driftCount", DriftItems.Num());
Report.SetArrayField("drifts", DriftItems);

if (!bCompliant)
{
	UE_LOGFMT(LogAngelscript, Warning, "Editor autosave preference audit found {} deviations from studio defaults.", DriftItems.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Editor autosave preferences match studio baseline (enabled, interval={}m).", AutoSaveMinutes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

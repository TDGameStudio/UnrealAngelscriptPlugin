/**
 * @version v1
 * @summary Audits DefaultEditor.ini for startup map validity, autosave cadence, and source control policy compliance across team workstations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-def-editor-ini-startup-autosave-policy
 */
/**
 * @begin check-def-editor-ini-startup-autosave-policy
 * @summary Reads DefaultEditor.ini startup map, autosave interval, and source control settings via GConfig and checks them against team standards.
 * @topic CodeMode
 */
FString MapsSection = "/Script/EngineSettings.GameMapsSettings";
FString LoadingSavingSection = "/Script/UnrealEd.EditorLoadingSavingSettings";

FString EditorStartupMap;
Config::GetString(MapsSection, "EditorStartupMap", EditorStartupMap, "DefaultEngine.ini");

bool bAutoSaveEnable = false;
Config::GetBool(LoadingSavingSection, "bAutoSaveEnable", bAutoSaveEnable, "DefaultEditor.ini");

int32 AutoSaveTimeMinutes = 0;
Config::GetInt(LoadingSavingSection, "AutoSaveTimeMinutes", AutoSaveTimeMinutes, "DefaultEditor.ini");

bool bMonitorContentDirs = false;
Config::GetBool(LoadingSavingSection, "bMonitorContentDirectories", bMonitorContentDirs, "DefaultEditor.ini");

bool bPromptForCheckout = false;
Config::GetBool(LoadingSavingSection, "bPromptForCheckoutOnAssetModification", bPromptForCheckout, "DefaultEditor.ini");

FJsonArray Findings;
if (EditorStartupMap.IsEmpty())
{
	Findings.AddString("EditorStartupMap is unset; team members may open heavy production maps on launch.");
}
else if (!UEditorAssetSubsystem::Get().DoesAssetExist(EditorStartupMap))
{
	Findings.AddString(FString::Format("EditorStartupMap '{}' does not exist in AssetRegistry.", EditorStartupMap));
}

if (!bAutoSaveEnable)
{
	Findings.AddString("bAutoSaveEnable is false in DefaultEditor.ini; designers risk losing unsaved work.");
}
else if (AutoSaveTimeMinutes < 5 || AutoSaveTimeMinutes > 30)
{
	Findings.AddString(FString::Format("AutoSaveTimeMinutes={} is outside recommended 5-30 minute range.", AutoSaveTimeMinutes));
}

if (!bPromptForCheckout)
{
	Findings.AddString("bPromptForCheckoutOnAssetModification is disabled; accidental local-only edits may occur.");
}

FJsonObject Report;
Report.SetBoolField("passed", Findings.Num() == 0);
Report.SetStringField("editorStartupMap", EditorStartupMap);
Report.SetBoolField("autoSaveEnabled", bAutoSaveEnable);
Report.SetNumberField("autoSaveTimeMinutes", AutoSaveTimeMinutes);
Report.SetBoolField("monitorContentDirectories", bMonitorContentDirs);
Report.SetBoolField("promptForCheckout", bPromptForCheckout);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited DefaultEditor.ini workflow policy: {} findings.", Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

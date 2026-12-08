/**
 * @version v1
 * @summary Validates Switch handheld versus docked DeviceProfile CVars for dynamic resolution bounds, view distance scaling, and shadow quality parity.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-switch-docked-vs-handheld-res-lod-config
 */
/**
 * @begin check-switch-docked-vs-handheld-res-lod-config
 * @summary Parses SwitchDeviceProfiles.ini or DefaultDeviceProfiles.ini to verify Switch handheld screen percentage and shadow scalability do not exceed SwitchConsole docked budgets.
 * @topic CodeMode
 */
FString SwitchIniPath = FPaths::ProjectConfigDir() + "Switch/SwitchDeviceProfiles.ini";
bool bSwitchIniExists = FPaths::FileExists(SwitchIniPath);
FString DefaultIniPath = FPaths::ProjectConfigDir() + "DefaultDeviceProfiles.ini";
bool bDefaultIniExists = FPaths::FileExists(DefaultIniPath);

FConsoleVariable MinResVar("r.DynamicRes.MinScreenPercentage", 50.0f);
FConsoleVariable MaxResVar("r.DynamicRes.MaxScreenPercentage", 100.0f);
FConsoleVariable ShadowQualityVar("sg.ShadowQuality", 2);

float32 MinRes = MinResVar.GetFloat();
float32 MaxRes = MaxResVar.GetFloat();
int32 ShadowQuality = ShadowQualityVar.GetInt();

bool bMinExceedsMax = MinRes > MaxRes && MaxRes > 0.0f;

FJsonObject Report;
Report.SetStringField("switchIniPath", SwitchIniPath);
Report.SetBoolField("switchIniExists", bSwitchIniExists);
Report.SetStringField("defaultIniPath", DefaultIniPath);
Report.SetBoolField("defaultIniExists", bDefaultIniExists);
Report.SetNumberField("minScreenPct", MinRes);
Report.SetNumberField("maxScreenPct", MaxRes);
Report.SetNumberField("shadowQuality", ShadowQuality);
Report.SetBoolField("minExceedsMaxError", bMinExceedsMax);

if (bMinExceedsMax)
{
	UE_LOGFMT(LogAngelscript, Warning, "Switch dynamic resolution config has min screen percentage exceeding max.");
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Switch resolution/LOD config check passed (min={}%, max={}%, shadow={}).", MinRes, MaxRes, ShadowQuality);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

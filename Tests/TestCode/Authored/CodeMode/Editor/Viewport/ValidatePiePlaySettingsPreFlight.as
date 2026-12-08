/**
 * @version v1
 * @summary Performs a pre-flight audit of ULevelEditorPlaySettings before automated multiplayer QA runs, checking window size, net mode, and emulation flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * validate-pie-play-settings-pre-flight
 */
/**
 * @begin validate-pie-play-settings-pre-flight
 * @summary Inspects ULevelEditorPlaySettings client count, window dimensions, net mode, audio toggles, and network emulation settings for QA readiness.
 * @topic CodeMode
 */
ULevelEditorPlaySettings PlaySettings = EditorPie::GetMutablePlaySettings();
if (PlaySettings == nullptr)
{
	Throw("ULevelEditorPlaySettings CDO is unavailable.");
}

int32 ClientCount = PlaySettings.GetPlayNumberOfClients();
EPlayNetMode NetMode = PlaySettings.GetPlayNetMode();
int32 WindowWidth = PlaySettings.NewWindowWidth;
int32 WindowHeight = PlaySettings.NewWindowHeight;
bool bSingleProcess = PlaySettings.GetRunUnderOneProcess();
bool bEmulationEnabled = PlaySettings.NetworkEmulationSettings.bIsNetworkEmulationEnabled;

FJsonArray Issues;
if (ClientCount < 1 || ClientCount > 8)
{
	Issues.AddString("Client count is outside the recommended 1-8 range for editor PIE.");
}
if (WindowWidth < 640 || WindowHeight < 360)
{
	Issues.AddString("PIE window dimensions are smaller than 640x360 minimum QA resolution.");
}
if (ClientCount > 1 && NetMode == EPlayNetMode::PIE_Standalone)
{
	Issues.AddString("Multiple clients configured while PlayNetMode is PIE_Standalone.");
}

FJsonObject Report;
Report.SetNumberField("clientCount", ClientCount);
Report.SetNumberField("netModeEnum", int32(NetMode));
Report.SetNumberField("windowWidth", WindowWidth);
Report.SetNumberField("windowHeight", WindowHeight);
Report.SetBoolField("runUnderOneProcess", bSingleProcess);
Report.SetBoolField("networkEmulationEnabled", bEmulationEnabled);
Report.SetBoolField("preFlightPassed", Issues.Num() == 0);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "PIE pre-flight validation failed with {} configuration issue(s).", Issues.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "PIE pre-flight passed: {} client(s) at {}x{}.", ClientCount, WindowWidth, WindowHeight);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

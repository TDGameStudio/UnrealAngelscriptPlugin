/**
 * @summary Configures ULevelEditorPlaySettings for a three-player listen-server PIE topology and requests a multiplayer play session via GEditor.
 * @topic CodeMode, EditorTest, Editor, Viewport, CodeModeEditor, Status:PendingBind, Fixture:EditorSceneLevel, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:EditorWorkflow
 */

/**
 * @begin launch-multi-client-listen-server-pie-session
 * @summary Sets PIE_ListenServer with three players on ULevelEditorPlaySettings and submits FRequestPlaySessionParams to GEditor->RequestPlaySession.
 * @topic CodeMode
 */
if (EditorPie::IsPlaySessionInProgress())
{
	Throw("A PIE session is already running; stop it before launching a new listen-server topology.");
}

ULevelEditorPlaySettings PlaySettings = EditorPie::GetMutablePlaySettings();
if (PlaySettings == nullptr)
{
	Throw("Unable to access ULevelEditorPlaySettings CDO.");
}

PlaySettings.SetPlayNetMode(EPlayNetMode::PIE_ListenServer);
PlaySettings.SetPlayNumberOfClients(3);
PlaySettings.SetRunUnderOneProcess(true);
PlaySettings.SetLaunchSeparateServer(false);

FRequestPlaySessionParams SessionParams;
SessionParams.WorldType = EPlaySessionWorldType::PlayInEditor;
SessionParams.EditorPlaySettings = PlaySettings;

EditorPie::RequestPlaySession(SessionParams);

FJsonObject Report;
Report.SetStringField("topology", "ListenServer");
Report.SetNumberField("requestedClients", 3);
Report.SetBoolField("runUnderOneProcess", true);
Report.SetBoolField("launchSeparateServer", false);
Report.SetBoolField("sessionRequested", true);

UE_LOGFMT(LogAngelscript, Log, "Requested 3-player ListenServer PIE session under one process.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

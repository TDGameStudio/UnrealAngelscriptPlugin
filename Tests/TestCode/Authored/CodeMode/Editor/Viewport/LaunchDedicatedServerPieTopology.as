/**
 * @version v1
 * @summary Configures ULevelEditorPlaySettings for a dedicated server plus two connected PIE clients on port 17777 and launches the session.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * launch-dedicated-server-pie-topology
 */
/**
 * @begin launch-dedicated-server-pie-topology
 * @summary Configures PIE_Client with bLaunchSeparateServer enabled on port 17777 and invokes GEditor->RequestPlaySession for dedicated server testing.
 * @topic CodeMode
 */
if (EditorPie::IsPlaySessionInProgress())
{
	Throw("Stop the active PIE session before launching a dedicated server topology.");
}

ULevelEditorPlaySettings PlaySettings = EditorPie::GetMutablePlaySettings();
if (PlaySettings == nullptr)
{
	Throw("Unable to retrieve ULevelEditorPlaySettings.");
}

const int32 ClientCount = 2;
const uint16 DedicatedPort = 17777;

PlaySettings.SetPlayNetMode(EPlayNetMode::PIE_Client);
PlaySettings.SetPlayNumberOfClients(ClientCount);
PlaySettings.SetLaunchSeparateServer(true);
PlaySettings.SetRunUnderOneProcess(true);
PlaySettings.ServerPort = DedicatedPort;

FRequestPlaySessionParams Params;
Params.WorldType = EPlaySessionWorldType::PlayInEditor;
Params.EditorPlaySettings = PlaySettings;
EditorPie::RequestPlaySession(Params);

FJsonObject Report;
Report.SetStringField("topology", "DedicatedServer");
Report.SetNumberField("clientCount", ClientCount);
Report.SetNumberField("serverPort", DedicatedPort);
Report.SetBoolField("separateServerEnabled", true);
Report.SetBoolField("sessionRequested", true);

UE_LOGFMT(LogAngelscript, Log, "Requested Dedicated Server PIE topology on port {} with {} client(s).", DedicatedPort, ClientCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

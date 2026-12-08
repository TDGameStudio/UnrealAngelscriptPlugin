/**
 * @version v1
 * @summary Inspects current PIE play state, active world type, net mode, simulation clock, and delta time for runtime session telemetry.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:EditorWorkflow
 *
 * inspect-pie-session-state-and-world-type
 */
/**
 * @begin inspect-pie-session-state-and-world-type
 * @summary Queries UEditorStatics::IsPlaying, UWorld::GetWorldType, GetNetMode, GetTimeSeconds, and GetDeltaSeconds to summarize active session state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for PIE session inspection.");
}

bool bIsPlaying = World.IsGameWorld();
EWorldType WorldType = World.GetWorldType();
ENetMode NetMode = World.GetNetMode();
float64 TimeSeconds = World.GetTimeSeconds();
float32 DeltaSeconds = World.GetDeltaSeconds();

FString WorldTypeLabel = "Other";
if (WorldType == EWorldType::Editor)
{
	WorldTypeLabel = "Editor";
}
else if (WorldType == EWorldType::PIE)
{
	WorldTypeLabel = "PIE";
}
else if (WorldType == EWorldType::Game)
{
	WorldTypeLabel = "Game";
}

FString NetModeLabel = "Standalone";
if (NetMode == ENetMode::NM_DedicatedServer)
{
	NetModeLabel = "DedicatedServer";
}
else if (NetMode == ENetMode::NM_ListenServer)
{
	NetModeLabel = "ListenServer";
}
else if (NetMode == ENetMode::NM_Client)
{
	NetModeLabel = "Client";
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetBoolField("isPlaying", bIsPlaying);
Report.SetStringField("worldType", WorldTypeLabel);
Report.SetStringField("netMode", NetModeLabel);
Report.SetNumberField("timeSeconds", TimeSeconds);
Report.SetNumberField("deltaSeconds", DeltaSeconds);
Report.SetBoolField("isPieActive", bIsPlaying && WorldType == EWorldType::PIE);

UE_LOGFMT(LogAngelscript, Log, "World {} [{}/{}] isPlaying={}, time={}s.", World.GetName(), WorldTypeLabel, NetModeLabel, bIsPlaying, TimeSeconds);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

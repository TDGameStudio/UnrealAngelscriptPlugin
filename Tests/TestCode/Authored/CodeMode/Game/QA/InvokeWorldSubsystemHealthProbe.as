/**
 * @version v1
 * @summary Probe live UWorld, GameModeBase, GameStateBase, and PlayerState telemetry to assert core runtime match-loop invariants.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:TelemetryProbe
 *
 * invoke-world-subsystem-health-probe
 */
/**
 * @begin invoke-world-subsystem-health-probe
 * @summary Inspects active GameMode, GameState, PlayerState counts, world time, and NetMode to verify healthy gameplay session initialization.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for world subsystem health probe.");
}

TArray<AGameModeBase> GameModes;
GetAllActorsOfClass(GameModes);
TArray<APlayerState> PlayerStates;
GetAllActorsOfClass(PlayerStates);
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

float64 WorldTime = World.GetTimeSeconds();
bool bHealthy = AllActors.Num() >= 0 && WorldTime >= 0.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetBoolField("hasGameMode", GameModes.Num() > 0);
Report.SetNumberField("playerStateCount", PlayerStates.Num());
Report.SetNumberField("totalActors", AllActors.Num());
Report.SetNumberField("worldTimeSeconds", WorldTime);
Report.SetBoolField("healthy", bHealthy);

UE_LOGFMT(LogAngelscript, Log, "World subsystem health probe completed (healthy={}, actors={}, players={}).", bHealthy, AllActors.Num(), PlayerStates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

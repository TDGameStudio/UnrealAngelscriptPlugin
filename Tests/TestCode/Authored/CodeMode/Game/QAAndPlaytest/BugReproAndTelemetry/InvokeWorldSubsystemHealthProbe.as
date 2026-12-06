/**
 * @version v1
 * @summary Probe live UWorld, GameModeBase, GameStateBase, and PlayerState telemetry to assert core runtime match-loop invariants.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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

AGameModeBase GameMode = World.GetAuthGameMode();
AGameStateBase GameState = World.GetGameState();
ENetMode NetMode = World.GetNetMode();
double WorldTime = World.GetTimeSeconds();
double DeltaSec = World.GetDeltaSeconds();

TArray<APlayerState> PlayerStates;
GetAllActorsOfClass(PlayerStates);

FJsonArray PlayerSummaries;
for (int32 Idx = 0; Idx < PlayerStates.Num(); ++Idx)
{
	APlayerState PS = PlayerStates[Idx];
	if (PS == nullptr)
	{
		continue;
	}

	FJsonObject PObj;
	PObj.SetStringField("playerName", PS.GetPlayerName());
	PObj.SetNumberField("playerId", PS.GetPlayerId());
	PObj.SetBoolField("isSpectator", PS.IsSpectator());
	PObj.SetBoolField("isABot", PS.IsABot());
	PlayerSummaries.AddObject(PObj);
}

bool bExpectsGameMode = (NetMode != ENetMode::NM_Client);
bool bHealthy = (!bExpectsGameMode || GameMode != nullptr) && (GameState != nullptr) && (WorldTime >= 0.0);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("netMode", int32(NetMode));
Report.SetBoolField("hasGameMode", GameMode != nullptr);
Report.SetBoolField("hasGameState", GameState != nullptr);
Report.SetNumberField("worldTimeSeconds", WorldTime);
Report.SetNumberField("deltaSeconds", DeltaSec);
Report.SetNumberField("playerStateCount", PlayerStates.Num());
Report.SetBoolField("healthy", bHealthy);
Report.SetArrayField("players", PlayerSummaries);

Log(f"World subsystem health probe completed (healthy={bHealthy}, players={PlayerStates.Num()}, worldTime={WorldTime}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

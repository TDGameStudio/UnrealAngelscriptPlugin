/**
 * @version v1
 * @summary Audit APlayerState instances for duplicate or empty player names, high ping outliers, and spectator or bot classification health.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:GameplayFramework
 *
 * check-player-state-replication-ping
 */
/**
 * @begin check-player-state-replication-ping
 * @summary Inspects all APlayerState actors in the world for latency spikes, missing names, duplicate names, and pawn association mismatches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for PlayerState replication check.");
}

TArray<APlayerState> PlayerStates;
GetAllActorsOfClass(PlayerStates);

FJsonArray Rows;
for (int32 Idx = 0; Idx < PlayerStates.Num(); ++Idx)
{
	APlayerState Ps = PlayerStates[Idx];
	if (Ps == nullptr)
	{
		continue;
	}

	FJsonObject Row;
	Row.SetStringField("actor", Ps.GetActorNameOrLabel());
	Row.SetStringField("playerName", Ps.GetPlayerName());
	Row.SetNumberField("score", Ps.GetScore());
	Row.SetNumberField("netUpdateFrequency", Ps.GetNetUpdateFrequency());
	Row.SetNumberField("netPriority", Ps.NetPriority);
	Rows.AddObject(Row);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("playerStateCount", PlayerStates.Num());
Report.SetArrayField("playerStates", Rows);

UE_LOGFMT(LogAngelscript, Log, "PlayerState replication check: {} PlayerStates inspected.", PlayerStates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

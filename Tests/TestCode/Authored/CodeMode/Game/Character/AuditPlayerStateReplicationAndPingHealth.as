/**
 * @version v1
 * @summary Audit APlayerState instances for duplicate or empty player names, high ping outliers, and spectator or bot classification health.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:GameplayFramework
 *
 * audit-player-state-replication-and-ping-health
 */
/**
 * @begin audit-player-state-replication-and-ping-health
 * @summary Inspects all APlayerState actors in the world for latency spikes, missing names, duplicate names, and pawn association mismatches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for PlayerState health audit.");
}

TArray<APlayerState> PlayerStates;
GetAllActorsOfClass(PlayerStates);

TMap<FString, int32> NameCounts;
FJsonArray Roster;
FJsonArray Alerts;
float64 MaxPingMs = 0.0;

for (int32 Index = 0; Index < PlayerStates.Num(); ++Index)
{
	APlayerState PS = PlayerStates[Index];
	if (PS == nullptr)
	{
		continue;
	}

	FString PlayerName = PS.GetPlayerName();
	float64 PingMs = PS.GetPingInMilliseconds();
	bool bIsBot = PS.IsABot();
	bool bIsSpectator = PS.IsSpectator();
	APawn Pawn = PS.GetPawn();

	if (PingMs > MaxPingMs)
	{
		MaxPingMs = PingMs;
	}

	if (NameCounts.Contains(PlayerName))
	{
		NameCounts[PlayerName] = NameCounts[PlayerName] + 1;
	}
	else
	{
		NameCounts.Add(PlayerName, 1);
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", PS.GetActorNameOrLabel());
	Entry.SetStringField("playerName", PlayerName);
	Entry.SetNumberField("playerId", PS.GetPlayerId());
	Entry.SetNumberField("pingMs", PingMs);
	Entry.SetBoolField("isBot", bIsBot);
	Entry.SetBoolField("isSpectator", bIsSpectator);
	Entry.SetBoolField("hasPawn", Pawn != nullptr);
	Roster.AddObject(Entry);

	if (PlayerName.IsEmpty())
	{
		FJsonObject Alert;
		Alert.SetStringField("actor", PS.GetActorNameOrLabel());
		Alert.SetStringField("issue", "EmptyPlayerName");
		Alerts.AddObject(Alert);
	}

	if (PingMs > 250.0 && !bIsBot)
	{
		FJsonObject Alert;
		Alert.SetStringField("actor", PS.GetActorNameOrLabel());
		Alert.SetStringField("playerName", PlayerName);
		Alert.SetStringField("issue", "HighLatencyPlayer");
		Alert.SetNumberField("pingMs", PingMs);
		Alerts.AddObject(Alert);
	}
}

for (auto Key, auto Value : NameCounts)
{
	if (!Key.IsEmpty() && Value > 1)
	{
		FJsonObject DupAlert;
		DupAlert.SetStringField("playerName", Key);
		DupAlert.SetNumberField("occurrences", Value);
		DupAlert.SetStringField("issue", "DuplicatePlayerName");
		Alerts.AddObject(DupAlert);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("playerStateCount", PlayerStates.Num());
Report.SetNumberField("maxPingMs", MaxPingMs);
Report.SetNumberField("alertCount", Alerts.Num());
Report.SetArrayField("roster", Roster);
Report.SetArrayField("alerts", Alerts);

Log(f"PlayerState audit checked {PlayerStates.Num()} entries (maxPing={MaxPingMs}ms, alerts={Alerts.Num()}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

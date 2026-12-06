/**
 * @version v1
 * @summary Detect orphaned or stale inactive APlayerState actors lacking a valid PlayerController owner after client disconnects.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detect-orphaned-disconnected-player-states
 */
/**
 * @begin detect-orphaned-disconnected-player-states
 * @summary Enumerate all APlayerState actors in the world to flag unowned active states or lingering inactive states outside GameState PlayerArray.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for orphaned PlayerState detection.");
}

TArray<AActor> AllPlayerStates;
GetAllActorsOfClass(APlayerState::StaticClass(), AllPlayerStates);

TArray<AActor> GameStateActors;
GetAllActorsOfClass(AGameStateBase::StaticClass(), GameStateActors);
AGameStateBase GameState = GameStateActors.Num() > 0 ? Cast<AGameStateBase>(GameStateActors[0]) : nullptr;

int32 ActiveOwnedCount = 0;
int32 UnownedNonBotCount = 0;
int32 MissingFromPlayerArrayCount = 0;
FJsonArray OrphanedStates;

for (int32 Idx = 0; Idx < AllPlayerStates.Num(); ++Idx)
{
	APlayerState PS = Cast<APlayerState>(AllPlayerStates[Idx]);
	if (PS == nullptr)
	{
		continue;
	}

	bool bInPlayerArray = (GameState != nullptr && GameState.PlayerArray.Contains(PS));
	bool bHasControllerOwner = (Cast<AController>(PS.GetOwner()) != nullptr);
	bool bIsBot = PS.IsABot();

	if (!bInPlayerArray)
	{
		MissingFromPlayerArrayCount += 1;
	}

	if (!bHasControllerOwner && !bIsBot)
	{
		UnownedNonBotCount += 1;
		FJsonObject Item;
		Item.SetStringField("actor", PS.GetActorNameOrLabel());
		Item.SetStringField("playerName", PS.GetPlayerName());
		Item.SetNumberField("playerId", PS.GetPlayerId());
		Item.SetBoolField("inGameStatePlayerArray", bInPlayerArray);
		Item.SetBoolField("isSpectator", PS.IsSpectator());
		Item.SetNumberField("lifeSpan", PS.GetLifeSpan());
		OrphanedStates.AddObject(Item);
	}
	else
	{
		ActiveOwnedCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalPlayerStatesInWorld", AllPlayerStates.Num());
Report.SetNumberField("activeOwnedOrBotCount", ActiveOwnedCount);
Report.SetNumberField("unownedNonBotCount", UnownedNonBotCount);
Report.SetNumberField("missingFromPlayerArrayCount", MissingFromPlayerArrayCount);
Report.SetArrayField("orphanedPlayerStates", OrphanedStates);

Log(f"PlayerState hygiene: {AllPlayerStates.Num()} total, {UnownedNonBotCount} unowned non-bots, {MissingFromPlayerArrayCount} absent from GameState PlayerArray.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

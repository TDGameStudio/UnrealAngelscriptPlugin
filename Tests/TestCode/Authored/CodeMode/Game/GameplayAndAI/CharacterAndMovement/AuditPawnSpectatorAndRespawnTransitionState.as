/**
 * @version v1
 * @summary Detect players stuck in spectator limbo or possessing hidden/collision-disabled pawns during respawn transitions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:GameplayFramework
 *
 * audit-pawn-spectator-and-respawn-transition-state
 */
/**
 * @begin audit-pawn-spectator-and-respawn-transition-state
 * @summary Cross-checks APlayerController, APlayerState spectator flags, and possessed pawn visibility/collision to catch broken respawn transitions.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for spectator and respawn state audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray LimboPlayers;
int32 ActiveSpectators = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	APlayerController PC = Controllers[Index];
	if (PC == nullptr)
	{
		continue;
	}

	APlayerState PS = PC.PlayerState;
	APawn Pawn = PC.GetPawn();
	bool bSpectator = PS != nullptr && PS.IsSpectator();
	bool bOnlySpectator = PS != nullptr && PS.IsOnlyASpectator();

	if (bSpectator)
	{
		ActiveSpectators += 1;
	}

	if (!bSpectator && Pawn == nullptr)
	{
		FJsonObject Item;
		Item.SetStringField("controller", PC.GetActorNameOrLabel());
		Item.SetStringField("playerName", PS != nullptr ? PS.GetPlayerName() : "Unknown");
		Item.SetStringField("issue", "NonSpectatorControllerWithoutPawn");
		LimboPlayers.AddObject(Item);
	}
	else if (bOnlySpectator && Pawn != nullptr && !Pawn.IsA(ASpectatorPawn::StaticClass()))
	{
		FJsonObject Item;
		Item.SetStringField("controller", PC.GetActorNameOrLabel());
		Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Item.SetStringField("issue", "SpectatorOnlyPlayerPossessingGameplayPawn");
		LimboPlayers.AddObject(Item);
	}
	else if (Pawn != nullptr && !bSpectator && (Pawn.IsHidden() || !Pawn.GetActorEnableCollision()))
	{
		FJsonObject Item;
		Item.SetStringField("controller", PC.GetActorNameOrLabel());
		Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Item.SetBoolField("isHidden", Pawn.IsHidden());
		Item.SetBoolField("collisionEnabled", Pawn.GetActorEnableCollision());
		Item.SetStringField("issue", "PossessedGameplayPawnHiddenOrNoCollision");
		LimboPlayers.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("activeSpectatorCount", ActiveSpectators);
Report.SetNumberField("limboCount", LimboPlayers.Num());
Report.SetArrayField("limboPlayers", LimboPlayers);

Log(f"Respawn transition audit checked {Controllers.Num()} controllers ({ActiveSpectators} spectators, {LimboPlayers.Num()} limbo issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

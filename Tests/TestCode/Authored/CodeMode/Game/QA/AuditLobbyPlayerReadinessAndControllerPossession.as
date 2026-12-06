/**
 * @version v1
 * @summary Audit active APlayerController instances for valid PlayerState bindings, possessed pawns, and active camera view targets during gameplay.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-lobby-player-readiness-and-controller-possession
 */
/**
 * @begin audit-lobby-player-readiness-and-controller-possession
 * @summary Iterates over all live APlayerController actors and flags missing APlayerState, unpossessed non-spectator controllers, or null view targets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for player controller possession audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Issues;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	APlayerController PC = Controllers[Idx];
	if (PC == nullptr)
	{
		continue;
	}

	APlayerState PS = PC.PlayerState;
	APawn Pawn = PC.GetPawn();
	AActor ViewTarget = PC.GetViewTarget();

	bool bMissingPlayerState = (PS == nullptr);
	bool bIsSpectator = (PS != nullptr && PS.IsSpectator());
	bool bUnpossessedActivePlayer = (!bIsSpectator && Pawn == nullptr);
	bool bMissingViewTarget = (ViewTarget == nullptr);

	if (bMissingPlayerState || bUnpossessedActivePlayer || bMissingViewTarget)
	{
		FJsonObject Item;
		Item.SetStringField("controller", PC.GetActorNameOrLabel());
		Item.SetBoolField("missingPlayerState", bMissingPlayerState);
		Item.SetBoolField("unpossessedActivePlayer", bUnpossessedActivePlayer);
		Item.SetBoolField("missingViewTarget", bMissingViewTarget);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetBoolField("passed", Issues.Num() == 0);
Report.SetArrayField("issues", Issues);

Log(f"PlayerController possession audit checked {Controllers.Num()} controllers ({Issues.Num()} binding/possession issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

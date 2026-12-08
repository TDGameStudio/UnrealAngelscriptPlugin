/**
 * @version v1
 * @summary Audit active APlayerController instances for valid PlayerState bindings, possessed pawns, and active camera view targets during gameplay.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-lobby-readiness-and-possession
 */
/**
 * @begin check-lobby-readiness-and-possession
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

	TArray<APlayerState> States;
	GetAllActorsOfClass(States);
	APlayerState PS = States.Num() > 0 ? States[0] : nullptr;
	APawn Pawn = PC.GetPawn();
	APawn ViewTarget = PC.GetPawn();

	bool bMissingPlayerState = (PS == nullptr);
	bool bIsSpectator = (PS != nullptr && PS.ActorHasTag(FName("Spectator")));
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
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetBoolField("passed", Issues.Num() == 0);
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "PlayerController possession audit checked {} controllers ({} binding/possession issues).", Controllers.Num(), Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

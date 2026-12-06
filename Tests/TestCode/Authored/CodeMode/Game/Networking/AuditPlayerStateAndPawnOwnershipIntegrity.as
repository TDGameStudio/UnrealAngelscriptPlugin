/**
 * @version v1
 * @summary Cross-reference PlayerController, Pawn, and PlayerState actors to detect orphaned states or unpossessed pawns.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-player-state-and-pawn-ownership-integrity
 */
/**
 * @begin audit-player-state-and-pawn-ownership-integrity
 * @summary Verify consistency between APlayerController, APawn, and APlayerState references in the active runtime world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for player ownership integrity audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

TArray<APlayerState> PlayerStates;
GetAllActorsOfClass(PlayerStates);

FJsonArray Issues;
int32 PossessedPawns = 0;
int32 UnpossessedPawns = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	APlayerController PC = Controllers[Index];
	if (PC == nullptr)
	{
		continue;
	}

	if (PC.PlayerState == nullptr)
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", PC.GetActorNameOrLabel());
		Issue.SetStringField("issue", "PlayerController has null PlayerState");
		Issues.AddObject(Issue);
	}

	APawn ControlledPawn = PC.GetControlledPawn();
	if (ControlledPawn != nullptr && ControlledPawn.GetPlayerState() != PC.PlayerState)
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", ControlledPawn.GetActorNameOrLabel());
		Issue.SetStringField("issue", "Controlled Pawn PlayerState mismatches PlayerController PlayerState");
		Issues.AddObject(Issue);
	}
}

for (int32 Index = 0; Index < Pawns.Num(); ++Index)
{
	APawn Pawn = Pawns[Index];
	if (Pawn == nullptr)
	{
		continue;
	}

	if (Pawn.GetController() != nullptr)
	{
		PossessedPawns += 1;
	}
	else
	{
		UnpossessedPawns += 1;
	}
}

int32 OrphanedPlayerStates = 0;
for (int32 Index = 0; Index < PlayerStates.Num(); ++Index)
{
	APlayerState PS = PlayerStates[Index];
	if (PS == nullptr)
	{
		continue;
	}

	if (PS.GetOwner() == nullptr && PS.GetPawn() == nullptr)
	{
		OrphanedPlayerStates += 1;
		FJsonObject Issue;
		Issue.SetStringField("actor", PS.GetActorNameOrLabel());
		Issue.SetStringField("issue", "PlayerState has neither Owner nor Pawn");
		Issues.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetNumberField("playerControllers", Controllers.Num());
Report.SetNumberField("pawns", Pawns.Num());
Report.SetNumberField("possessedPawns", PossessedPawns);
Report.SetNumberField("unpossessedPawns", UnpossessedPawns);
Report.SetNumberField("playerStates", PlayerStates.Num());
Report.SetNumberField("orphanedPlayerStates", OrphanedPlayerStates);
Report.SetArrayField("issues", Issues);

Log(f"Player ownership audit: {Controllers.Num()} PCs, {Pawns.Num()} Pawns, {PlayerStates.Num()} PlayerStates, {Issues.Num()} integrity issues.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

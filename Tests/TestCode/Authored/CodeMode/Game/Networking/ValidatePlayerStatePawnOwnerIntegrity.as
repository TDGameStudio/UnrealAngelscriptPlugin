/**
 * @version v1
 * @summary Cross-reference PlayerController, Pawn, and PlayerState actors to detect orphaned states or unpossessed pawns.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-player-state-pawn-owner-integrity
 */
/**
 * @begin validate-player-state-pawn-owner-integrity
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

	APlayerState PCState = PC.GetPlayerState();
	if (PCState == nullptr)
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", PC.GetActorNameOrLabel());
		Issue.SetStringField("issue", "PlayerController has null PlayerState");
		Issues.AddObject(Issue);
	}

	APawn ControlledPawn = PC.GetPawn();
	if (ControlledPawn != nullptr && ControlledPawn.GetPlayerState() != PCState)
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

	bool bLinkedToPawn = false;
	for (int32 PawnIdx = 0; PawnIdx < Pawns.Num(); ++PawnIdx)
	{
		if (Pawns[PawnIdx] != nullptr && Pawns[PawnIdx].GetPlayerState() == PS)
		{
			bLinkedToPawn = true;
			break;
		}
	}

	if (PS.GetOwner() == nullptr && !bLinkedToPawn)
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

UE_LOGFMT(LogAngelscript, Log, "Player ownership audit: {} PCs, {} Pawns, {} PlayerStates, {} integrity issues.", Controllers.Num(), Pawns.Num(), PlayerStates.Num(), Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

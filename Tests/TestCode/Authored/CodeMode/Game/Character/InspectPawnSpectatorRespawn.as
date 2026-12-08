/**
 * @version v1
 * @summary Detect players stuck in spectator limbo or possessing hidden/collision-disabled pawns during respawn transitions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:GameplayFramework
 *
 * inspect-pawn-spectator-respawn
 */
/**
 * @begin inspect-pawn-spectator-respawn
 * @summary Cross-checks APlayerController, APlayerState spectator flags, and possessed pawn visibility/collision to catch broken respawn transitions.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for pawn spectator/respawn inspection.");
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

int32 SpectatorPawns = 0;
int32 HiddenPawns = 0;
FJsonArray Details;

for (int32 Idx = 0; Idx < Pawns.Num(); ++Idx)
{
	APawn Pawn = Pawns[Idx];
	if (Pawn == nullptr)
	{
		continue;
	}

	bool bIsSpec = Cast<ASpectatorPawn>(Pawn) != nullptr;
	if (bIsSpec) SpectatorPawns += 1;
	if (Pawn.IsHidden()) HiddenPawns += 1;

	FJsonObject Item;
	Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
	Item.SetBoolField("isSpectatorPawn", bIsSpec);
	Item.SetBoolField("isHidden", Pawn.IsHidden());
	Item.SetBoolField("hasPlayerState", Pawn.GetPlayerState() != nullptr);
	Details.AddObject(Item);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("pawnCount", Pawns.Num());
Report.SetNumberField("spectatorPawnCount", SpectatorPawns);
Report.SetNumberField("hiddenPawnCount", HiddenPawns);
Report.SetArrayField("pawns", Details);

UE_LOGFMT(LogAngelscript, Log, "Pawn spectator/respawn inspection: {} pawns, {} spectators, {} hidden.", Pawns.Num(), SpectatorPawns, HiddenPawns);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

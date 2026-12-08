/**
 * @version v1
 * @summary Detect unpossessed and orphaned APawn instances still active or ticking in the current runtime world.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:GameplayFramework
 *
 * detect-unpossessed-and-orphaned-pawns
 */
/**
 * @begin detect-unpossessed-and-orphaned-pawns
 * @summary Scans all APawn actors to separate possessed pawns from unpossessed pawns that remain visible, ticking, or holding stale player states.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for unpossessed pawn detection.");
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

FJsonArray Orphaned;
for (int32 Idx = 0; Idx < Pawns.Num(); ++Idx)
{
	APawn Pawn = Pawns[Idx];
	if (Pawn == nullptr)
	{
		continue;
	}

	if (Pawn.GetController() == nullptr)
	{
		FJsonObject Item;
		Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Item.SetStringField("class", FString::Format("{}", Pawn.GetClass().GetName()));
		Item.SetBoolField("isHidden", Pawn.IsHidden());
		Item.SetBoolField("isTicking", Pawn.IsActorTickEnabled());
		Orphaned.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("pawnCount", Pawns.Num());
Report.SetNumberField("orphanedCount", Orphaned.Num());
Report.SetArrayField("orphanedPawns", Orphaned);

UE_LOGFMT(LogAngelscript, Log, "Unpossessed pawn check: {} pawns, {} unpossessed.", Pawns.Num(), Orphaned.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

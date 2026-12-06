/**
 * @version v1
 * @summary Detect unpossessed and orphaned APawn instances still active or ticking in the current runtime world.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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
	Throw("No active UWorld available for unpossessed pawn scan.");
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

FJsonArray UnpossessedList;
int32 PossessedCount = 0;
int32 TickingOrphanCount = 0;

for (int32 Index = 0; Index < Pawns.Num(); ++Index)
{
	APawn Pawn = Pawns[Index];
	if (Pawn == nullptr)
	{
		continue;
	}

	AController Ctrl = Pawn.GetController();
	if (Ctrl != nullptr)
	{
		PossessedCount += 1;
		continue;
	}

	bool bTicking = Pawn.IsActorTickEnabled();
	if (bTicking)
	{
		TickingOrphanCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
	Entry.SetStringField("class", Pawn.GetClass().GetName());
	Entry.SetBoolField("isHidden", Pawn.IsHidden());
	Entry.SetBoolField("tickEnabled", bTicking);
	Entry.SetBoolField("hasPlayerState", Pawn.PlayerState != nullptr);
	Entry.SetNumberField("speedCmPerSec", Pawn.GetVelocity().Size());
	UnpossessedList.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalPawns", Pawns.Num());
Report.SetNumberField("possessedCount", PossessedCount);
Report.SetNumberField("unpossessedCount", UnpossessedList.Num());
Report.SetNumberField("tickingOrphanCount", TickingOrphanCount);
Report.SetArrayField("unpossessedPawns", UnpossessedList);

Log(f"Pawn possession scan: {PossessedCount} possessed, {UnpossessedList.Num()} unpossessed ({TickingOrphanCount} ticking).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Audits all active PlayerControllers and Pawns in the current PIE or game world, checking possession links, network authority, and spawn positions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeDeepDebug
 *
 * check-pie-player-controllers-and-pawns
 */
/**
 * @begin check-pie-player-controllers-and-pawns
 * @summary Enumerates APlayerController and APawn actors in the active world to detect unpossessed pawns or controllers missing a controlled pawn.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for PlayerController and Pawn audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

int32 UnpossessedControllers = 0;
FJsonArray ControllerList;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	APlayerController Pc = Controllers[Index];
	if (Pc == nullptr)
	{
		continue;
	}

	APawn ControlledPawn = Pc.GetPawn();
	bool bHasPawn = ControlledPawn != nullptr;
	if (!bHasPawn)
	{
		UnpossessedControllers += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("controller", Pc.GetActorNameOrLabel());
	Entry.SetBoolField("hasAuthority", Pc.HasAuthority());
	Entry.SetBoolField("hasControlledPawn", bHasPawn);
	Entry.SetStringField("pawnName", bHasPawn ? ControlledPawn.GetActorNameOrLabel() : "None");
	if (bHasPawn)
	{
		FVector PawnLoc = ControlledPawn.GetActorLocation();
		Entry.SetNumberField("pawnX", PawnLoc.X);
		Entry.SetNumberField("pawnY", PawnLoc.Y);
		Entry.SetNumberField("pawnZ", PawnLoc.Z);
	}
	ControllerList.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("playerControllerCount", Controllers.Num());
Report.SetNumberField("totalPawnCount", Pawns.Num());
Report.SetNumberField("controllersWithoutPawn", UnpossessedControllers);
Report.SetArrayField("controllers", ControllerList);

if (UnpossessedControllers > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} PlayerController(s) without a possessed Pawn in {}.", UnpossessedControllers, World.GetName());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} PlayerController(s) and {} Pawn(s) in {}.", Controllers.Num(), Pawns.Num(), World.GetName());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

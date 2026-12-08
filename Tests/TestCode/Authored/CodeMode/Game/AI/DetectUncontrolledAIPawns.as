/**
 * @version v1
 * @summary Detects non-player pawns lacking an AIController possession after spawn or level streaming.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AIController
 *
 * detect-uncontrolled-ai-pawns
 */
/**
 * @begin detect-uncontrolled-ai-pawns
 * @summary Scans all runtime APawn actors that are not player-controlled and flags those with a null controller or missing AIController.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for uncontrolled AI pawn detection.");
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

FJsonArray UncontrolledPawns;
int32 PlayerPawnCount = 0;
int32 AIControlledCount = 0;

for (int32 Index = 0; Index < Pawns.Num(); ++Index)
{
	APawn Pawn = Pawns[Index];
	if (Pawn == nullptr || Pawn.IsHidden())
	{
		continue;
	}

	if (Pawn.IsPlayerControlled())
	{
		PlayerPawnCount += 1;
		continue;
	}

	AController Controller = Pawn.GetController();
	AAIController AI = Cast<AAIController>(Controller);
	if (AI != nullptr)
	{
		AIControlledCount += 1;
		continue;
	}

	FVector Pos = Pawn.GetActorLocation();
	FJsonObject Entry;
	Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
	Entry.SetStringField("class", Pawn.GetClass().GetName().ToString());
	Entry.SetStringField("controllerClass", Controller != nullptr ? Controller.GetClass().GetName().ToString() : "None");
	Entry.SetNumberField("x", Pos.X);
	Entry.SetNumberField("y", Pos.Y);
	Entry.SetNumberField("z", Pos.Z);
	UncontrolledPawns.AddObject(Entry);
	UE_LOGFMT(LogAngelscript, Warning, "Non-player pawn {} has no AAIController.", Pawn.GetActorNameOrLabel());
}

FJsonObject Report;
Report.SetNumberField("totalPawns", Pawns.Num());
Report.SetNumberField("playerPawns", PlayerPawnCount);
Report.SetNumberField("aiControlledPawns", AIControlledCount);
Report.SetNumberField("uncontrolledCount", UncontrolledPawns.Num());
Report.SetArrayField("uncontrolledPawns", UncontrolledPawns);

UE_LOGFMT(LogAngelscript, Log, "Uncontrolled AI pawn audit: {} uncontrolled non-player pawns out of {} total.", UncontrolledPawns.Num(), Pawns.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

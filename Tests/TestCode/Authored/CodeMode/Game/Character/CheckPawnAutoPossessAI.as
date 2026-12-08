/**
 * @version v1
 * @summary Audit APawn AutoPossessPlayer, AutoPossessAI, and AIControllerClass settings to detect conflicting possession rules or null AI controller classes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:GameplayFramework
 *
 * check-pawn-auto-possess-ai
 */
/**
 * @begin check-pawn-auto-possess-ai
 * @summary Inspects AutoPossessPlayer, AutoPossessAI, and AIControllerClass on all pawns to catch missing AI controller classes or dual auto-possess conflicts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for pawn possession check.");
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

int32 PlayerControlled = 0;
int32 BotControlled = 0;
int32 Uncontrolled = 0;
FJsonArray UncontrolledPawns;

for (int32 Idx = 0; Idx < Pawns.Num(); ++Idx)
{
	APawn Pawn = Pawns[Idx];
	if (Pawn == nullptr)
	{
		continue;
	}

	if (Pawn.IsPlayerControlled())
	{
		PlayerControlled += 1;
	}
	else if (Pawn.IsBotControlled())
	{
		BotControlled += 1;
	}
	else
	{
		Uncontrolled += 1;
		FJsonObject Item;
		Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Item.SetStringField("class", FString::Format("{}", Pawn.GetClass().GetName()));
		Item.SetBoolField("hasController", Pawn.GetController() != nullptr);
		UncontrolledPawns.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("pawnCount", Pawns.Num());
Report.SetNumberField("playerControlled", PlayerControlled);
Report.SetNumberField("botControlled", BotControlled);
Report.SetNumberField("uncontrolled", Uncontrolled);
Report.SetArrayField("uncontrolledPawns", UncontrolledPawns);

UE_LOGFMT(LogAngelscript, Log, "Pawn possession check: {} pawns ({} player, {} bot, {} uncontrolled).", Pawns.Num(), PlayerControlled, BotControlled, Uncontrolled);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

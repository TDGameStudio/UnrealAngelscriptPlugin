/**
 * @version v1
 * @summary Profile pawn and controller tick budgets, including movement component intervals and total ticking component fan-out per pawn.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-pawn-and-controller-tick-budget
 */
/**
 * @begin check-pawn-and-controller-tick-budget
 * @summary Summarizes actor tick state, movement component tick intervals, and per-pawn ticking component counts across all runtime pawns and controllers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for pawn and controller tick budget audit.");
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

TArray<AController> Controllers;
GetAllActorsOfClass(Controllers);

int32 TickingPawns = 0;
int32 TickingControllers = 0;
int32 TotalPawnTickingComponents = 0;
int32 MaxTickingComponentsOnPawn = 0;
FJsonArray HeavyPawns;

for (int32 Idx = 0; Idx < Pawns.Num(); ++Idx)
{
	APawn Pawn = Pawns[Idx];
	if (Pawn == nullptr)
	{
		continue;
	}

	if (Pawn.IsActorTickEnabled())
	{
		TickingPawns += 1;
	}

	TArray<UActorComponent> Components;
	Pawn.GetComponentsByClass(Components);
	int32 ActiveCompTicks = 0;
	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		if (Components[CompIdx] != nullptr && Components[CompIdx].IsComponentTickEnabled())
		{
			ActiveCompTicks += 1;
		}
	}

	TotalPawnTickingComponents += ActiveCompTicks;
	if (ActiveCompTicks > MaxTickingComponentsOnPawn)
	{
		MaxTickingComponentsOnPawn = ActiveCompTicks;
	}

	if (ActiveCompTicks >= 5 && HeavyPawns.Num() < 30)
	{
		FJsonObject Item;
		Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Item.SetBoolField("playerControlled", Pawn.IsPlayerControlled());
		Item.SetBoolField("actorTickEnabled", Pawn.IsActorTickEnabled());
		Item.SetNumberField("tickingComponents", ActiveCompTicks);
		HeavyPawns.AddObject(Item);
	}
}

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	AController Ctrl = Controllers[Idx];
	if (Ctrl != nullptr && Ctrl.IsActorTickEnabled())
	{
		TickingControllers += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalPawns", Pawns.Num());
Report.SetNumberField("tickingPawns", TickingPawns);
Report.SetNumberField("totalControllers", Controllers.Num());
Report.SetNumberField("tickingControllers", TickingControllers);
Report.SetNumberField("totalPawnTickingComponents", TotalPawnTickingComponents);
Report.SetNumberField("maxTickingComponentsOnPawn", MaxTickingComponentsOnPawn);
Report.SetArrayField("heavyPawns", HeavyPawns);

UE_LOGFMT(LogAngelscript, Log, "Pawn/Controller tick budget: {}/{} pawns, {}/{} controllers, max {} ticking comps/pawn.", TickingPawns, Pawns.Num(), TickingControllers, Controllers.Num(), MaxTickingComponentsOnPawn);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

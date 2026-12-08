/**
 * @version v1
 * @summary Detects AI agents stuck in Moving path-following status while exhibiting near-zero pawn velocity.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AIController
 *
 * detect-stalled-path-following-components
 */
/**
 * @begin detect-stalled-path-following-components
 * @summary Inspects UPathFollowingComponent status and pawn velocity across all AAIControllers to flag stalled navigation moves.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for stalled PathFollowingComponent detection.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Stalled;
int32 Checked = 0;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	AAIController AI = Controllers[Idx];
	if (AI == nullptr || AI.GetPawn() == nullptr)
	{
		continue;
	}

	APawn Pawn = AI.GetPawn();
	TArray<UPathFollowingComponent> PathComps;
	AI.GetComponentsByClass(PathComps);
	if (PathComps.Num() == 0 || PathComps[0] == nullptr)
	{
		continue;
	}

	Checked += 1;
	UPrimitiveComponent RootPrim = Cast<UPrimitiveComponent>(Pawn.GetRootComponent());
	float64 Speed = (RootPrim != nullptr) ? RootPrim.GetPhysicsLinearVelocity().Size() : 0.0;
	if (PathComps[0].IsActive() && Speed < 2.0 && AI.IsActorTickEnabled())
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Entry.SetNumberField("speedCmS", Speed);
		Stalled.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("checkedPathComponents", Checked);
Report.SetNumberField("stalledCount", Stalled.Num());
Report.SetArrayField("stalled", Stalled);

UE_LOGFMT(LogAngelscript, Log, "Checked {} AI PathFollowingComponents: {} potentially stalled.", Checked, Stalled.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
/**
 * @version v1
 * @summary Detects AI agents stuck in Moving path-following status while exhibiting near-zero pawn velocity.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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
	Throw("No active UWorld available for stalled path-following audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

float64 MinMovingSpeed = 15.0;
FJsonArray StalledAgents;
int32 MovingCount = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	APawn Pawn = AI.GetPawn();
	UPathFollowingComponent PathComp = AI.GetPathFollowingComponent();
	if (Pawn == nullptr || PathComp == nullptr)
	{
		continue;
	}

	EPathFollowingStatus MoveStatus = PathComp.GetStatus();
	if (MoveStatus != EPathFollowingStatus::Moving)
	{
		continue;
	}

	MovingCount += 1;
	float64 HorizontalSpeed = Pawn.GetVelocity().Size2D();
	if (HorizontalSpeed < MinMovingSpeed)
	{
		FVector GoalLoc = PathComp.GetMoveGoalLocation();
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Entry.SetNumberField("speed2D", HorizontalSpeed);
		Entry.SetNumberField("distanceToGoal", Pawn.GetActorLocation().Distance(GoalLoc));
		Entry.SetBoolField("hasValidPath", PathComp.HasValidPath());
		StalledAgents.AddObject(Entry);
		Warning(f"Stalled AI move: {Pawn.GetActorNameOrLabel()} is Moving at {HorizontalSpeed} cm/s.");
	}
}

FJsonObject Report;
Report.SetNumberField("totalControllers", Controllers.Num());
Report.SetNumberField("movingAgents", MovingCount);
Report.SetNumberField("stalledAgentCount", StalledAgents.Num());
Report.SetArrayField("stalledAgents", StalledAgents);

Log(f"Path-following stall audit: {StalledAgents.Num()} stalled out of {MovingCount} moving AI agents.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

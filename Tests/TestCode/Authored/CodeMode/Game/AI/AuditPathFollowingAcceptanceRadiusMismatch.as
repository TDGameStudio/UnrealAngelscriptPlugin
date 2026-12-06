/**
 * @version v1
 * @summary Audits active AI move goals where the pawn is closer than its capsule diameter yet still moving without completing.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AIController
 *
 * audit-path-following-acceptance-radius-mismatch
 */
/**
 * @begin audit-path-following-acceptance-radius-mismatch
 * @summary Compares pawn capsule radius against remaining distance to UPathFollowingComponent goal to spot oscillating move requests.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for acceptance radius mismatch audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray OscillatingMoves;
int32 ActiveMoveCount = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	ACharacter CharPawn = Cast<ACharacter>(AI.GetPawn());
	UPathFollowingComponent PathComp = AI.GetPathFollowingComponent();
	if (CharPawn == nullptr || PathComp == nullptr)
	{
		continue;
	}

	if (PathComp.GetStatus() != EPathFollowingStatus::Moving)
	{
		continue;
	}

	ActiveMoveCount += 1;
	UCapsuleComponent Capsule = CharPawn.CapsuleComponent;
	float64 CapsuleRadius = Capsule != nullptr ? float64(Capsule.GetScaledCapsuleRadius()) : 42.0;

	FVector PawnLoc = CharPawn.GetActorLocation();
	FVector GoalLoc = PathComp.GetMoveGoalLocation();
	float64 Dist2D = FVector::Dist2D(PawnLoc, GoalLoc);
	float64 DeltaZ = Math::Abs(PawnLoc.Z - GoalLoc.Z);

	if (Dist2D < CapsuleRadius * 1.25 && DeltaZ > 40.0)
	{
		FJsonObject Entry;
		Entry.SetStringField("pawn", CharPawn.GetActorNameOrLabel());
		Entry.SetNumberField("capsuleRadius", CapsuleRadius);
		Entry.SetNumberField("dist2DToGoal", Dist2D);
		Entry.SetNumberField("deltaZToGoal", DeltaZ);
		OscillatingMoves.AddObject(Entry);
		Warning(f"AI {CharPawn.GetActorNameOrLabel()} is within {Dist2D}cm 2D of goal with {DeltaZ}cm Z offset.");
	}
}

FJsonObject Report;
Report.SetNumberField("activeMoves", ActiveMoveCount);
Report.SetNumberField("oscillationCandidateCount", OscillatingMoves.Num());
Report.SetArrayField("oscillationCandidates", OscillatingMoves);

Log(f"Acceptance radius audit: {OscillatingMoves.Num()} near-goal vertical-mismatch candidates out of {ActiveMoveCount} active moves.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

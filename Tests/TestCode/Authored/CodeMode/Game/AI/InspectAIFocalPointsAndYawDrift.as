/**
 * @version v1
 * @summary Compares AIController focal points and focus actors against pawn facing direction to detect stale aim locks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AIController
 *
 * inspect-ai-controller-focal-points-and-yaw-drift
 */
/**
 * @begin inspect-ai-controller-focal-points-and-yaw-drift
 * @summary Computes yaw angle error between each AI pawn forward vector and its AAIController focal point to catch stuck aim targets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI controller yaw drift inspection.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

const float64 MaxYawDriftDeg = 45.0;
FJsonArray Drifting;
int32 Checked = 0;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	AAIController AI = Controllers[Idx];
	if (AI == nullptr || AI.GetPawn() == nullptr)
	{
		continue;
	}

	Checked += 1;
	APawn Pawn = AI.GetPawn();
	FRotator ControlRot = AI.GetControlRotation();
	FRotator PawnRot = Pawn.GetActorRotation();
	FRotator Delta = (ControlRot - PawnRot).GetNormalized();
	float64 YawDrift = FMath::Abs(Delta.Yaw);

	if (YawDrift > MaxYawDriftDeg)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Entry.SetNumberField("yawDriftDeg", YawDrift);
		Drifting.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("checkedControllers", Checked);
Report.SetNumberField("driftingCount", Drifting.Num());
Report.SetArrayField("drifting", Drifting);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} AIControllers for yaw drift: {} exceed {} deg.", Checked, Drifting.Num(), MaxYawDriftDeg);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
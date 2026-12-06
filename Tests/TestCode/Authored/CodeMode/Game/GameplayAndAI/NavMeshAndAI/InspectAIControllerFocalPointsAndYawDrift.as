/**
 * @version v1
 * @summary Compares AIController focal points and focus actors against pawn facing direction to detect stale aim locks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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
	Throw("No active UWorld available for focal point yaw drift inspection.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

float64 HighYawDriftDegrees = 90.0;
FJsonArray DriftList;
int32 FocusedAgents = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr || AI.GetPawn() == nullptr)
	{
		continue;
	}

	APawn Pawn = AI.GetPawn();
	FVector FocalPt = AI.GetFocalPoint();
	AActor FocusActor = AI.GetFocusActor();
	if (FocusActor == nullptr && FocalPt.SizeSquared() > 1.0e18)
	{
		continue;
	}

	FocusedAgents += 1;
	FVector ToFocal = (FocalPt - Pawn.GetActorLocation());
	ToFocal.Z = 0.0;
	if (ToFocal.SizeSquared() < 1.0)
	{
		continue;
	}

	FVector Forward2D = Pawn.GetActorForwardVector();
	Forward2D.Z = 0.0;
	float64 CosAngle = FVector::DotProduct(Forward2D.GetSafeNormal(), ToFocal.GetSafeNormal());
	float64 YawErrorDeg = Math::RadiansToDegrees(Math::Acos(Math::Clamp(CosAngle, -1.0, 1.0)));

	if (YawErrorDeg > HighYawDriftDegrees)
	{
		FJsonObject Entry;
		Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Entry.SetStringField("focusActor", FocusActor != nullptr ? FocusActor.GetActorNameOrLabel() : "LocationOnly");
		Entry.SetNumberField("yawErrorDegrees", YawErrorDeg);
		Entry.SetNumberField("distanceToFocal", Pawn.GetActorLocation().Distance(FocalPt));
		DriftList.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("focusedAgents", FocusedAgents);
Report.SetNumberField("highYawDriftCount", DriftList.Num());
Report.SetArrayField("highYawDriftAgents", DriftList);

Log(f"Focal point yaw drift audit: {DriftList.Num()} agents exceeding {HighYawDriftDegrees} deg error out of {FocusedAgents} focused.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

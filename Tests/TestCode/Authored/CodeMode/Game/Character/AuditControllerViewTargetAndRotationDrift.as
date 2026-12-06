/**
 * @version v1
 * @summary Audit APlayerController view targets and control-rotation drift against possessed pawns to catch unintended view hijacks or roll anomalies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:GameplayFramework
 *
 * audit-controller-view-target-and-rotation-drift
 */
/**
 * @begin audit-controller-view-target-and-rotation-drift
 * @summary Compares each APlayerController's GetViewTarget and GetControlRotation against its possessed pawn to flag detached cameras or roll skew.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for controller view-target audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Anomalies;
FJsonArray Summaries;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	APlayerController PC = Controllers[Index];
	if (PC == nullptr)
	{
		continue;
	}

	APawn Pawn = PC.GetPawn();
	AActor ViewTarget = PC.GetViewTarget();
	FRotator ControlRot = PC.GetControlRotation();

	FJsonObject Info;
	Info.SetStringField("controller", PC.GetActorNameOrLabel());
	Info.SetStringField("pawn", Pawn != nullptr ? Pawn.GetActorNameOrLabel() : "None");
	Info.SetStringField("viewTarget", ViewTarget != nullptr ? ViewTarget.GetActorNameOrLabel() : "None");
	Info.SetNumberField("controlPitch", ControlRot.Pitch);
	Info.SetNumberField("controlYaw", ControlRot.Yaw);
	Info.SetNumberField("controlRoll", ControlRot.Roll);
	Summaries.AddObject(Info);

	if (ViewTarget == nullptr)
	{
		FJsonObject Item;
		Item.SetStringField("controller", PC.GetActorNameOrLabel());
		Item.SetStringField("issue", "NullViewTarget");
		Anomalies.AddObject(Item);
	}
	else if (Pawn != nullptr && ViewTarget != Pawn)
	{
		float64 Dist = ViewTarget.GetActorLocation().Distance(Pawn.GetActorLocation());
		if (Dist > 3000.0)
		{
			FJsonObject Item;
			Item.SetStringField("controller", PC.GetActorNameOrLabel());
			Item.SetStringField("viewTarget", ViewTarget.GetActorNameOrLabel());
			Item.SetNumberField("distanceFromPawnCm", Dist);
			Item.SetStringField("issue", "ViewTargetFarFromPossessedPawn");
			Anomalies.AddObject(Item);
		}
	}

	if (Math::Abs(ControlRot.Roll) > 5.0)
	{
		FJsonObject Item;
		Item.SetStringField("controller", PC.GetActorNameOrLabel());
		Item.SetNumberField("controlRoll", ControlRot.Roll);
		Item.SetStringField("issue", "NonZeroControlRotationRoll");
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("controllers", Summaries);
Report.SetArrayField("anomalies", Anomalies);

Log(f"View target and rotation audit inspected {Controllers.Num()} controllers ({Anomalies.Num()} anomalies).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

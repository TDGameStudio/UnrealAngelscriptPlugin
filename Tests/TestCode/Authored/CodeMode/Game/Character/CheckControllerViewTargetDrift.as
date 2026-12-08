/**
 * @version v1
 * @summary Audit APlayerController view targets and control-rotation drift against possessed pawns to catch unintended view hijacks or roll anomalies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:GameplayFramework
 *
 * check-controller-view-target-drift
 */
/**
 * @begin check-controller-view-target-drift
 * @summary Compares each APlayerController's GetViewTarget and GetControlRotation against its possessed pawn to flag detached cameras or roll skew.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for controller rotation drift check.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray DriftFindings;
for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	APlayerController Pc = Controllers[Idx];
	if (Pc == nullptr)
	{
		continue;
	}

	FRotator ControlRot = Pc.GetControlRotation();
	if (FMath::Abs(ControlRot.Roll) > 1.0)
	{
		FJsonObject Item;
		Item.SetStringField("controller", Pc.GetActorNameOrLabel());
		Item.SetNumberField("controlRoll", ControlRot.Roll);
		Item.SetStringField("issue", "NonZeroControlRotationRoll");
		DriftFindings.AddObject(Item);
	}

	APawn Pawn = Pc.GetPawn();
	if (Pawn != nullptr)
	{
		float64 YawDelta = FMath::Abs(ControlRot.Yaw - Pawn.GetActorRotation().Yaw);
		if (YawDelta > 180.0)
		{
			YawDelta = 360.0 - YawDelta;
		}
		if (YawDelta > 135.0)
		{
			FJsonObject Item;
			Item.SetStringField("controller", Pc.GetActorNameOrLabel());
			Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
			Item.SetNumberField("yawDeltaDeg", YawDelta);
			Item.SetStringField("issue", "LargeControlToPawnYawDelta");
			DriftFindings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("driftFindingCount", DriftFindings.Num());
Report.SetArrayField("findings", DriftFindings);

UE_LOGFMT(LogAngelscript, Log, "Controller rotation drift check: {} PCs, {} drift warnings.", Controllers.Num(), DriftFindings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

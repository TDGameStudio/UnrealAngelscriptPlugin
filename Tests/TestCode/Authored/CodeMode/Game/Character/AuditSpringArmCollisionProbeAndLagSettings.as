/**
 * @version v1
 * @summary Audit USpringArmComponent collision probe configuration and camera lag settings to catch disabled collision probes or sluggish lag parameters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CameraDiagnostics
 *
 * audit-spring-arm-collision-probe-and-lag-settings
 */
/**
 * @begin audit-spring-arm-collision-probe-and-lag-settings
 * @summary Evaluates bDoCollisionTest, ProbeSize, bEnableCameraLag, CameraLagSpeed, and CameraLagMaxDistance across all spring arms in the world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for spring arm probe and lag audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray Issues;
int32 SpringArmCount = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Owner = Actors[ActorIdx];
	if (Owner == nullptr)
	{
		continue;
	}

	TArray<USpringArmComponent> Arms;
	Owner.GetComponentsByClass(Arms);

	for (int32 ArmIdx = 0; ArmIdx < Arms.Num(); ++ArmIdx)
	{
		USpringArmComponent Arm = Arms[ArmIdx];
		if (Arm == nullptr)
		{
			continue;
		}

		SpringArmCount += 1;

		if (!Arm.bDoCollisionTest && Arm.TargetArmLength > 50.0)
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", Arm.GetName());
			Item.SetStringField("issue", "CollisionTestDisabledOnExtendedSpringArm");
			Item.SetNumberField("targetArmLength", Arm.TargetArmLength);
			Issues.AddObject(Item);
		}

		if (Arm.bDoCollisionTest && Arm.ProbeSize <= 1.0)
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", Arm.GetName());
			Item.SetStringField("issue", "ProbeSizeTooSmallMayClipGeometry");
			Item.SetNumberField("probeSize", Arm.ProbeSize);
			Issues.AddObject(Item);
		}

		if (Arm.bEnableCameraLag && (Arm.CameraLagSpeed <= 0.5 || Arm.CameraLagMaxDistance > 1000.0))
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", Arm.GetName());
			Item.SetStringField("issue", "SluggishOrUnboundedCameraLag");
			Item.SetNumberField("cameraLagSpeed", Arm.CameraLagSpeed);
			Item.SetNumberField("cameraLagMaxDistance", Arm.CameraLagMaxDistance);
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("springArmCount", SpringArmCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"Spring arm config audit inspected {SpringArmCount} components ({Issues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

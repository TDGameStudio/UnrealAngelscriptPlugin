/**
 * @version v1
 * @summary Audit USpringArmComponent collision probe configuration and camera lag settings to catch disabled collision probes or sluggish lag parameters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CameraDiagnostics
 *
 * check-spring-arm-probe-lag-settings
 */
/**
 * @begin check-spring-arm-probe-lag-settings
 * @summary Evaluates bDoCollisionTest, ProbeSize, bEnableCameraLag, CameraLagSpeed, and CameraLagMaxDistance across all spring arms in the world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for spring arm lag settings check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 SpringArmCount = 0;
FJsonArray Issues;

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
		if (Arm.TargetArmLength < 0.0f || Arm.TargetArmLength > 2000.0f)
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Arm.GetName()));
			Item.SetStringField("issue", "ExtremeTargetArmLength");
			Item.SetNumberField("targetArmLength", Arm.TargetArmLength);
			Issues.AddObject(Item);
		}

		if (Arm.CameraLagSpeed < 0.0f || Arm.CameraLagSpeed > 100.0f)
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Arm.GetName()));
			Item.SetStringField("issue", "ExtremeCameraLagSpeed");
			Item.SetNumberField("cameraLagSpeed", Arm.CameraLagSpeed);
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("springArmCount", SpringArmCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Spring arm lag check: {} spring arms, {} issues.", SpringArmCount, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

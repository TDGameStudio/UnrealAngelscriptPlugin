/**
 * @version v1
 * @summary Audit USpringArmComponent probe occlusion compression by comparing TargetArmLength against live SpringEndpoint distance.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CameraDiagnostics
 *
 * inspect-spring-arm-probe-occlusion
 */
/**
 * @begin inspect-spring-arm-probe-occlusion
 * @summary Measures real-time spring arm compression ratios across all actors and flags cameras collapsed into the character due to collision occlusion.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for spring arm occlusion inspection.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 SpringArmCount = 0;
FJsonArray Occluded;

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
		FVector Start = Arm.GetWorldLocation();
		FVector Endpoint = Arm.GetSocketLocation(FName("SpringEndpoint"));
		float64 ActualLen = Start.Distance(Endpoint);
		if (Arm.TargetArmLength > 10.0f && ActualLen < float64(Arm.TargetArmLength) * 0.5)
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Arm.GetName()));
			Item.SetNumberField("targetArmLength", Arm.TargetArmLength);
			Item.SetNumberField("actualLength", ActualLen);
			Occluded.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("springArmCount", SpringArmCount);
Report.SetNumberField("compressedCount", Occluded.Num());
Report.SetArrayField("compressedArms", Occluded);

UE_LOGFMT(LogAngelscript, Log, "Spring arm occlusion inspection: {} spring arms, {} compressed.", SpringArmCount, Occluded.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

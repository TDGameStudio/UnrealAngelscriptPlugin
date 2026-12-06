/**
 * @version v1
 * @summary Audit USpringArmComponent probe occlusion compression by comparing TargetArmLength against live SpringEndpoint distance.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CameraDiagnostics
 *
 * audit-spring-arm-probe-occlusion-and-compression
 */
/**
 * @begin audit-spring-arm-probe-occlusion-and-compression
 * @summary Measures real-time spring arm compression ratios across all actors and flags cameras collapsed into the character due to collision occlusion.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for spring arm occlusion audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray CompressedArms;
int32 TotalSpringArms = 0;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Owner = AllActors[ActorIdx];
	if (Owner == nullptr)
	{
		continue;
	}

	TArray<USpringArmComponent> Arms;
	Owner.GetComponentsByClass(Arms);

	for (int32 ArmIdx = 0; ArmIdx < Arms.Num(); ++ArmIdx)
	{
		USpringArmComponent Arm = Arms[ArmIdx];
		if (Arm == nullptr || !Arm.IsActive())
		{
			continue;
		}

		TotalSpringArms += 1;
		float64 TargetLen = Arm.TargetArmLength;
		FVector Origin = Arm.GetWorldLocation();
		FVector Endpoint = Arm.GetSocketLocation(n"SpringEndpoint");
		float64 ActualDist = Origin.Distance(Endpoint);
		bool bFixed = Arm.IsCollisionFixApplied();

		if (TargetLen > 10.0)
		{
			float64 Ratio = ActualDist / TargetLen;
			if (bFixed || Ratio < 0.35)
			{
				FJsonObject Entry;
				Entry.SetStringField("owner", Owner.GetActorNameOrLabel());
				Entry.SetStringField("component", Arm.GetName());
				Entry.SetNumberField("targetArmLength", TargetLen);
				Entry.SetNumberField("actualLength", ActualDist);
				Entry.SetNumberField("compressionRatio", Ratio);
				Entry.SetBoolField("collisionFixApplied", bFixed);
				CompressedArms.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalSpringArms", TotalSpringArms);
Report.SetNumberField("compressedCount", CompressedArms.Num());
Report.SetArrayField("compressedSpringArms", CompressedArms);

Log(f"Spring arm occlusion audit scanned {TotalSpringArms} arms ({CompressedArms.Num()} compressed/occluded).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

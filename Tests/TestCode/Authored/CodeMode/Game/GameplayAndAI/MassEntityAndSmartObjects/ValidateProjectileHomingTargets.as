/**
 * @version v1
 * @summary Validates homing UProjectileMovementComponent targets to detect null, hidden, or extreme-distance HomingTargetComponent references.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ProjectileMovement
 *
 * validate-projectile-homing-targets
 */
/**
 * @begin validate-projectile-homing-targets
 * @summary Inspects every homing projectile for valid HomingTargetComponent pointers, target owner visibility, and reasonable acceleration.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for projectile homing target validation.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

const float32 MaxHomingRangeCm = 100000.0f;
int32 HomingProjectileCount = 0;
FJsonArray InvalidHomingTargets;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UProjectileMovementComponent> ProjComps;
	Actor.GetComponentsByClass(ProjComps);
	for (int32 CompIdx = 0; CompIdx < ProjComps.Num(); ++CompIdx)
	{
		UProjectileMovementComponent Proj = ProjComps[CompIdx];
		if (Proj == nullptr || !Proj.bIsHomingProjectile)
		{
			continue;
		}

		HomingProjectileCount += 1;
		USceneComponent TargetComp = Proj.HomingTargetComponent;
		bool bMissingTarget = (TargetComp == nullptr);
		bool bZeroAccel = (Proj.HomingAccelerationMagnitude <= 0.0f);
		bool bTargetHidden = false;
		float32 DistanceToTarget = 0.0f;

		if (TargetComp != nullptr)
		{
			AActor TargetOwner = TargetComp.GetOwner();
			if (TargetOwner != nullptr)
			{
				bTargetHidden = TargetOwner.IsHidden();
				DistanceToTarget = Actor.GetActorLocation().Distance(TargetOwner.GetActorLocation());
			}
		}

		bool bOutOfRange = DistanceToTarget > MaxHomingRangeCm;
		if (bMissingTarget || bZeroAccel || bTargetHidden || bOutOfRange)
		{
			FJsonObject Item;
			Item.SetStringField("projectileActor", Actor.GetActorNameOrLabel());
			Item.SetBoolField("missingTarget", bMissingTarget);
			Item.SetBoolField("zeroAcceleration", bZeroAccel);
			Item.SetBoolField("targetHidden", bTargetHidden);
			Item.SetNumberField("distanceToTargetCm", DistanceToTarget);
			Item.SetNumberField("homingAcceleration", Proj.HomingAccelerationMagnitude);
			InvalidHomingTargets.AddObject(Item);
			Warning(f"Homing projectile {Actor.GetActorNameOrLabel()} has invalid target state (missing={bMissingTarget}, dist={DistanceToTarget}).");
		}
	}
}

FJsonObject Report;
Report.SetNumberField("homingProjectileCount", HomingProjectileCount);
Report.SetNumberField("invalidTargetCount", InvalidHomingTargets.Num());
Report.SetArrayField("invalidHomingTargets", InvalidHomingTargets);

Log(f"Projectile homing audit: {InvalidHomingTargets.Num()} invalid targets out of {HomingProjectileCount} homing projectiles.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

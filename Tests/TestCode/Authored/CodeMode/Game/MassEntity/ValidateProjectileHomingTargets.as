/**
 * @summary Validates homing UProjectileMovementComponent targets to detect null, hidden, or extreme-distance HomingTargetComponent references.
 * @topic CodeMode, GameHost, Game, MassEntity, CodeModeGame, Status:SupportedNow, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ProjectileMovement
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
		if (Proj == nullptr)
		{
			continue;
		}

		const USceneComponent TargetComp = Proj.GetHomingTargetComponent();
		if (TargetComp == nullptr)
		{
			continue;
		}

		HomingProjectileCount += 1;
		bool bZeroSpeed = (Proj.InitialSpeed <= 0.0f && Proj.MaxSpeed <= 0.0f);
		bool bTargetHidden = false;
		bool bMissingOwner = false;
		float32 DistanceToTarget = 0.0f;

		AActor TargetOwner = TargetComp.GetOwner();
		if (TargetOwner == nullptr)
		{
			bMissingOwner = true;
		}
		else
		{
			bTargetHidden = TargetOwner.IsHidden();
			DistanceToTarget = float32(Actor.GetActorLocation().Distance(TargetOwner.GetActorLocation()));
		}

		bool bOutOfRange = DistanceToTarget > MaxHomingRangeCm;
		if (bMissingOwner || bZeroSpeed || bTargetHidden || bOutOfRange)
		{
			FJsonObject Item;
			Item.SetStringField("projectileActor", Actor.GetActorNameOrLabel());
			Item.SetBoolField("missingTargetOwner", bMissingOwner);
			Item.SetBoolField("zeroSpeedConfig", bZeroSpeed);
			Item.SetBoolField("targetHidden", bTargetHidden);
			Item.SetNumberField("distanceToTargetCm", DistanceToTarget);
			Item.SetNumberField("initialSpeed", Proj.InitialSpeed);
			InvalidHomingTargets.AddObject(Item);
			UE_LOGFMT(LogAngelscript, Warning, "Homing projectile {} has invalid target state (missingOwner={}, dist={}).", Actor.GetActorNameOrLabel(), bMissingOwner, DistanceToTarget);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("homingProjectileCount", HomingProjectileCount);
Report.SetNumberField("invalidTargetCount", InvalidHomingTargets.Num());
Report.SetArrayField("invalidHomingTargets", InvalidHomingTargets);

UE_LOGFMT(LogAngelscript, Log, "Projectile homing audit: {} invalid targets out of {} homing projectiles.", InvalidHomingTargets.Num(), HomingProjectileCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

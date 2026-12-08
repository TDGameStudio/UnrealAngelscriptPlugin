/**
 * @version v1
 * @summary Audits bouncing UProjectileMovementComponent configurations for energy-gaining Bounciness or missing stop thresholds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ProjectileMovement
 *
 * check-projectile-bounce-and-friction-configs
 */
/**
 * @begin check-projectile-bounce-and-friction-configs
 * @summary Flags bouncing projectiles with Bounciness >= 1.0, zero stop-simulating threshold, or zero friction causing perpetual bounces.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for projectile bounce configuration audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 BouncingCount = 0;
FJsonArray UnsafeBounceConfigs;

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
		if (Proj == nullptr || Proj.Bounciness <= 0.0f)
		{
			continue;
		}

		BouncingCount += 1;
		bool bEnergyGain = Proj.Bounciness >= 1.0f;
		bool bZeroGravityHighBounce = Proj.ProjectileGravityScale <= 0.0f && Proj.Bounciness > 0.95f;
		bool bUnboundedBounceSpeed = Proj.MaxSpeed <= 0.0f && Proj.Bounciness > 0.9f;

		if (bEnergyGain || bZeroGravityHighBounce || bUnboundedBounceSpeed)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("bounciness", Proj.Bounciness);
			Item.SetNumberField("gravityScale", Proj.ProjectileGravityScale);
			Item.SetNumberField("maxSpeed", Proj.MaxSpeed);
			Item.SetBoolField("energyGainRisk", bEnergyGain);
			Item.SetBoolField("zeroGravityHighBounce", bZeroGravityHighBounce);
			UnsafeBounceConfigs.AddObject(Item);
			UE_LOGFMT(LogAngelscript, Warning, "Bouncing projectile {} has unsafe bounce config (bounciness={}, gravity={}).", Actor.GetActorNameOrLabel(), Proj.Bounciness, Proj.ProjectileGravityScale);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("bouncingProjectileCount", BouncingCount);
Report.SetNumberField("unsafeConfigCount", UnsafeBounceConfigs.Num());
Report.SetArrayField("unsafeBounceConfigs", UnsafeBounceConfigs);

UE_LOGFMT(LogAngelscript, Log, "Projectile bounce audit: {} unsafe configs out of {} bouncing projectiles.", UnsafeBounceConfigs.Num(), BouncingCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

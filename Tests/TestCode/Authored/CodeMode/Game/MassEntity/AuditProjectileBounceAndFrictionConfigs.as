/**
 * @version v1
 * @summary Audits bouncing UProjectileMovementComponent configurations for energy-gaining Bounciness or missing stop thresholds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ProjectileMovement
 *
 * audit-projectile-bounce-and-friction-configs
 */
/**
 * @begin audit-projectile-bounce-and-friction-configs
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
		if (Proj == nullptr || !Proj.bShouldBounce)
		{
			continue;
		}

		BouncingCount += 1;
		bool bEnergyGain = Proj.Bounciness >= 1.0f;
		bool bZeroStopThreshold = Proj.BounceVelocityStopSimulatingThreshold <= 0.0f;
		bool bNoDamping = Proj.Friction <= 0.0f && Proj.Bounciness > 0.95f;

		if (bEnergyGain || bZeroStopThreshold || bNoDamping)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("bounciness", Proj.Bounciness);
			Item.SetNumberField("friction", Proj.Friction);
			Item.SetNumberField("stopThreshold", Proj.BounceVelocityStopSimulatingThreshold);
			Item.SetBoolField("energyGainRisk", bEnergyGain);
			Item.SetBoolField("zeroStopThreshold", bZeroStopThreshold);
			UnsafeBounceConfigs.AddObject(Item);
			Warning(f"Bouncing projectile {Actor.GetActorNameOrLabel()} has unsafe bounce config (bounciness={Proj.Bounciness}, stop={Proj.BounceVelocityStopSimulatingThreshold}).");
		}
	}
}

FJsonObject Report;
Report.SetNumberField("bouncingProjectileCount", BouncingCount);
Report.SetNumberField("unsafeConfigCount", UnsafeBounceConfigs.Num());
Report.SetArrayField("unsafeBounceConfigs", UnsafeBounceConfigs);

Log(f"Projectile bounce audit: {UnsafeBounceConfigs.Num()} unsafe configs out of {BouncingCount} bouncing projectiles.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

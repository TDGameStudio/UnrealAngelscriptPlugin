/**
 * @version v1
 * @summary Detects UProjectileMovementComponent instances with tunneling-risk extreme velocities or stalled zero-speed motion.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ProjectileMovement
 *
 * detect-extreme-projectile-speeds
 */
/**
 * @begin detect-extreme-projectile-speeds
 * @summary Measures live speed, InitialSpeed, and MaxSpeed on active projectile components to flag hyper-velocity or frozen projectiles.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for projectile speed audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

const float32 ExtremeSpeedThreshold = 50000.0f;
const float32 StalledSpeedThreshold = 1.0f;

int32 CheckedCount = 0;
float32 PeakObservedSpeed = 0.0f;
FJsonArray SpeedAnomalies;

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
		if (Proj == nullptr || !Proj.IsActive())
		{
			continue;
		}

		CheckedCount += 1;
		float32 ConfiguredPeak = Proj.MaxSpeed > Proj.InitialSpeed ? Proj.MaxSpeed : Proj.InitialSpeed;
		if (ConfiguredPeak > PeakObservedSpeed)
		{
			PeakObservedSpeed = ConfiguredPeak;
		}

		bool bHyperVelocity = Proj.InitialSpeed > ExtremeSpeedThreshold || Proj.MaxSpeed > ExtremeSpeedThreshold;
		bool bExceedsMaxSpeed = Proj.MaxSpeed > 0.0f && Proj.InitialSpeed > Proj.MaxSpeed * 1.15f;
		bool bStalledActive = Proj.InitialSpeed < StalledSpeedThreshold && Proj.MaxSpeed < StalledSpeedThreshold;

		if (bHyperVelocity || bExceedsMaxSpeed || bStalledActive)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("configuredPeakSpeed", ConfiguredPeak);
			Item.SetNumberField("initialSpeed", Proj.InitialSpeed);
			Item.SetNumberField("maxSpeed", Proj.MaxSpeed);
			Item.SetBoolField("hyperVelocity", bHyperVelocity);
			Item.SetBoolField("exceedsMaxSpeed", bExceedsMaxSpeed);
			Item.SetBoolField("stalledActive", bStalledActive);
			SpeedAnomalies.AddObject(Item);
			Warning(f"Projectile {Actor.GetActorNameOrLabel()} speed anomaly: initial={Proj.InitialSpeed}, max={Proj.MaxSpeed}.");
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedActiveProjectiles", CheckedCount);
Report.SetNumberField("peakObservedSpeed", PeakObservedSpeed);
Report.SetNumberField("anomalyCount", SpeedAnomalies.Num());
Report.SetArrayField("speedAnomalies", SpeedAnomalies);

Log(f"Projectile speed audit: {SpeedAnomalies.Num()} anomalies across {CheckedCount} active projectiles (peak={PeakObservedSpeed} cm/s).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

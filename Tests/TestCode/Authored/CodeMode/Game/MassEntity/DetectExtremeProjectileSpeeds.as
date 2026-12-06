/**
 * @version v1
 * @summary Detects UProjectileMovementComponent instances with tunneling-risk extreme velocities or stalled zero-speed motion.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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
		float32 CurrentSpeed = Proj.Velocity.Size();
		if (CurrentSpeed > PeakObservedSpeed)
		{
			PeakObservedSpeed = CurrentSpeed;
		}

		bool bHyperVelocity = CurrentSpeed > ExtremeSpeedThreshold || Proj.InitialSpeed > ExtremeSpeedThreshold;
		bool bExceedsMaxSpeed = Proj.MaxSpeed > 0.0f && CurrentSpeed > Proj.MaxSpeed * 1.15f;
		bool bStalledActive = CurrentSpeed < StalledSpeedThreshold && Proj.InitialSpeed > 10.0f;

		if (bHyperVelocity || bExceedsMaxSpeed || bStalledActive)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("currentSpeed", CurrentSpeed);
			Item.SetNumberField("initialSpeed", Proj.InitialSpeed);
			Item.SetNumberField("maxSpeed", Proj.MaxSpeed);
			Item.SetBoolField("hyperVelocity", bHyperVelocity);
			Item.SetBoolField("exceedsMaxSpeed", bExceedsMaxSpeed);
			Item.SetBoolField("stalledActive", bStalledActive);
			SpeedAnomalies.AddObject(Item);
			Warning(f"Projectile {Actor.GetActorNameOrLabel()} speed anomaly: current={CurrentSpeed}, initial={Proj.InitialSpeed}, max={Proj.MaxSpeed}.");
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

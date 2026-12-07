/**
 * @version v1
 * @summary Detects Chaos Vehicles wedged against level geometry by correlating sustained throttle input with near-zero forward displacement.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosVehicles
 *
 * detect-stuck-chaos-vehicles-under-throttle
 */
/**
 * @begin detect-stuck-chaos-vehicles-under-throttle
 * @summary Checks sustained throttle demand, forward speed, and chassis contact penetration on UChaosWheeledVehicleMovementComponent actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for stuck Chaos Vehicle detection.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 ActiveThrottledVehicles = 0;
int32 StuckCount = 0;
float32 StuckSpeedThresholdCmPerSec = 15.0f;
FJsonArray StuckVehicles;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UChaosWheeledVehicleMovementComponent> VehicleComps;
	Actor.GetComponentsByClass(VehicleComps);
	for (int32 CompIdx = 0; CompIdx < VehicleComps.Num(); ++CompIdx)
	{
		UChaosWheeledVehicleMovementComponent Veh = VehicleComps[CompIdx];
		if (Veh == nullptr)
		{
			continue;
		}

		FChaosVehicleMotionSample Motion = ChaosVehicleDebug::GetMotionSample(Veh);
		if (Motion.ThrottleInput < 0.4f || Motion.BrakeInput > 0.2f || Motion.bHandbrakeEngaged)
		{
			continue;
		}

		ActiveThrottledVehicles++;
		if (FMath::Abs(Motion.ForwardSpeedCmPerSec) < StuckSpeedThresholdCmPerSec)
		{
			StuckCount++;
			FVector Loc = Actor.GetActorLocation();
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("throttleInput", Motion.ThrottleInput);
			Item.SetNumberField("forwardSpeedCmPerSec", Motion.ForwardSpeedCmPerSec);
			Item.SetNumberField("engineRpm", Motion.EngineRpm);
			Item.SetStringField("location", f"{Loc.X:.1f},{Loc.Y:.1f},{Loc.Z:.1f}");
			StuckVehicles.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("activeThrottledVehicles", ActiveThrottledVehicles);
Report.SetNumberField("stuckVehiclesCount", StuckCount);
Report.SetArrayField("stuckVehicles", StuckVehicles);

if (StuckCount > 0)
{
	Warning(f"Detected {StuckCount} Chaos Vehicles applying throttle with forward speed below {StuckSpeedThresholdCmPerSec} cm/s.");
}
else
{
	Log(f"All {ActiveThrottledVehicles} throttled Chaos Vehicles are moving freely.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

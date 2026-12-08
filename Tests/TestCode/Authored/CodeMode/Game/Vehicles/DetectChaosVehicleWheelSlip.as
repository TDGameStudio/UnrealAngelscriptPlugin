/**
 * @version v1
 * @summary Detects Chaos wheeled vehicle wheelspin, excessive lateral slip, and conflicting brake-versus-drive torque anomalies at runtime.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosVehicles
 *
 * detect-chaos-vehicle-wheel-slip-and-torque-anomalies
 */
/**
 * @begin detect-chaos-vehicle-wheel-slip-and-torque-anomalies
 * @summary Evaluates per-wheel longitudinal slip, lateral slip angle, drive torque, and brake torque on UChaosWheeledVehicleMovementComponent instances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Vehicle wheel slip and torque audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedVehicles = 0;
int32 AnomalyVehicles = 0;
float32 ExtremeSlipThreshold = 2.5f;
FJsonArray FlaggedVehicles;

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

		AuditedVehicles++;
		TArray<FChaosWheelDynamicsSample> Samples;
		ChaosVehicleDebug::GetWheelDynamicsSamples(Veh, Samples);

		int32 SlippingWheels = 0;
		int32 BrakeThrottleConflicts = 0;
		float32 PeakSlip = 0.0f;

		for (int32 W = 0; W < Samples.Num(); ++W)
		{
			FChaosWheelDynamicsSample S = Samples[W];
			float32 SlipMag = FMath::Max(FMath::Abs(S.LongitudinalSlip), FMath::Abs(S.LateralSlip));
			if (SlipMag > PeakSlip)
			{
				PeakSlip = SlipMag;
			}
			if (SlipMag > ExtremeSlipThreshold)
			{
				SlippingWheels++;
			}
			if (FMath::Abs(S.DriveTorque) > 50.0f && S.BrakeTorque > 50.0f)
			{
				BrakeThrottleConflicts++;
			}
		}

		if (SlippingWheels > 0 || BrakeThrottleConflicts > 0)
		{
			AnomalyVehicles++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("slippingWheels", SlippingWheels);
			Item.SetNumberField("brakeThrottleConflicts", BrakeThrottleConflicts);
			Item.SetNumberField("peakSlipRatio", PeakSlip);
			FlaggedVehicles.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedVehicles", AuditedVehicles);
Report.SetNumberField("anomalyVehicles", AnomalyVehicles);
Report.SetArrayField("flaggedVehicles", FlaggedVehicles);

if (AnomalyVehicles > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} Chaos Vehicles with runaway wheel slip or simultaneous drive and brake torque conflicts.", AnomalyVehicles);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited wheel slip and torque dynamics cleanly across {} Chaos Vehicles.", AuditedVehicles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

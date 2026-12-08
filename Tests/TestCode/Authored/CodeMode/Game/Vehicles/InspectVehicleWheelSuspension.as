/**
 * @version v1
 * @summary Inspects Chaos wheeled vehicle per-wheel ground contact, suspension compression ratios, and wheel-raycast penetration anomalies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:Physics
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-vehicle-wheel-suspension
 */
/**
 * @begin inspect-vehicle-wheel-suspension
 * @summary Audits UChaosWheeledVehicleMovementComponent wheel telemetry across active vehicles to detect bottomed-out springs, NaN suspension forces, or airborne stuck wheels.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Chaos vehicle wheel and suspension audit.");
}

const float32 BottomedOutRatio = 0.98f;

TArray<FChaosVehicleWheelDiagnostics> VehicleList;
ChaosDebug::GetWheeledVehicleDiagnostics(World, VehicleList);

int32 WheelsAudited = 0;
FJsonArray Anomalies;

for (int32 v = 0; v < VehicleList.Num(); ++v)
{
	FChaosVehicleWheelDiagnostics Veh = VehicleList[v];
	TArray<FChaosWheelTelemetry> Wheels;
	ChaosDebug::GetVehicleWheelTelemetry(Veh.VehicleActor, Wheels);

	int32 BottomedWheels = 0;
	int32 AirborneWheels = 0;

	for (int32 w = 0; w < Wheels.Num(); ++w)
	{
		FChaosWheelTelemetry Wh = Wheels[w];
		WheelsAudited += 1;

		bool bNonFiniteForce = (!FMath::IsFinite(Wh.SpringForce) || !FMath::IsFinite(Wh.CompressionRatio));
		bool bBottomedOut = (Wh.CompressionRatio >= BottomedOutRatio);
		bool bInvalidSlip = (!FMath::IsFinite(Wh.SlipAngleDeg) || FMath::Abs(Wh.AngularVelocityRadSec) > 500.0f);

		if (bBottomedOut)
		{
			BottomedWheels += 1;
		}
		if (!Wh.bInContact)
		{
			AirborneWheels += 1;
		}

		if (bNonFiniteForce || bInvalidSlip)
		{
			FJsonObject WheelEntry;
			WheelEntry.SetStringField("vehicle", Veh.VehicleLabel);
			WheelEntry.SetNumberField("wheelIndex", w);
			WheelEntry.SetNumberField("compressionRatio", Wh.CompressionRatio);
			WheelEntry.SetNumberField("springForce", Wh.SpringForce);
			WheelEntry.SetBoolField("nonFiniteForce", bNonFiniteForce);
			WheelEntry.SetBoolField("invalidSlip", bInvalidSlip);
			Anomalies.AddObject(WheelEntry);
		}
	}

	if (Wheels.Num() > 0 && (BottomedWheels == Wheels.Num() || (AirborneWheels == Wheels.Num() && Veh.LinearSpeedCmPerSec < 5.0f && Veh.bIsChassisSleeping)))
	{
		FJsonObject VehEntry;
		VehEntry.SetStringField("vehicle", Veh.VehicleLabel);
		VehEntry.SetNumberField("wheelCount", Wheels.Num());
		VehEntry.SetNumberField("bottomedWheels", BottomedWheels);
		VehEntry.SetNumberField("airborneWheels", AirborneWheels);
		VehEntry.SetBoolField("sleepingAirborne", AirborneWheels == Wheels.Num() && Veh.bIsChassisSleeping);
		Anomalies.AddObject(VehEntry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("vehiclesAudited", VehicleList.Num());
Report.SetNumberField("wheelsAudited", WheelsAudited);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Chaos vehicle wheel audit detected {} suspension or contact anomalies across {} vehicles.", Anomalies.Num(), VehicleList.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Chaos vehicle wheel and suspension audit passed across {} vehicles ({} wheels).", VehicleList.Num(), WheelsAudited);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

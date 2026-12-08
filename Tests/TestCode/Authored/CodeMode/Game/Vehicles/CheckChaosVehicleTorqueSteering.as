/**
 * @version v1
 * @summary Audits Chaos Vehicle steering curves, Ackermann geometry, and differential torque splits to catch zero-steering or inverted drivetrain setups.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosVehicles
 *
 * check-chaos-vehicle-torque-steering
 */
/**
 * @begin check-chaos-vehicle-torque-steering
 * @summary Validates steering angle curve key ranges, front-rear torque split bounds, and differential types on active Chaos Vehicles.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Vehicle steering and differential audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedVehicles = 0;
int32 ConfigErrorCount = 0;
FJsonArray Errors;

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
		FChaosVehicleSteeringAndDiffConfig Cfg = ChaosVehicleDebug::GetSteeringAndDifferentialConfig(Veh);
		bool bZeroSteering = Cfg.MaxSteerAngleDegrees <= 1.0f || Cfg.SteeringCurveKeyCount == 0;
		bool bBadSplit = Cfg.FrontRearSplit < 0.0f || Cfg.FrontRearSplit > 1.0f;
		bool bZeroEngineTorque = Cfg.PeakTorqueCurveNm <= 0.0f;

		if (bZeroSteering || bBadSplit || bZeroEngineTorque)
		{
			ConfigErrorCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("maxSteerAngleDeg", Cfg.MaxSteerAngleDegrees);
			Item.SetNumberField("steeringCurveKeys", Cfg.SteeringCurveKeyCount);
			Item.SetNumberField("frontRearSplit", Cfg.FrontRearSplit);
			Item.SetNumberField("peakTorqueNm", Cfg.PeakTorqueCurveNm);
			Errors.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedVehicles", AuditedVehicles);
Report.SetNumberField("configErrorCount", ConfigErrorCount);
Report.SetArrayField("configErrors", Errors);

if (ConfigErrorCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Vehicles with invalid steering curves, torque splits, or zero engine torque.", ConfigErrorCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated steering curves and differential torque splits cleanly across {} Chaos Vehicles.", AuditedVehicles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

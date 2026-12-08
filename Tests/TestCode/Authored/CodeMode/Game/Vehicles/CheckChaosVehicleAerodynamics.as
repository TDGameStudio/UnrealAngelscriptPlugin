/**
 * @version v1
 * @summary Audits Chaos Vehicle aerodynamics, downforce coefficients, and center-of-mass offsets to catch unstable high-speed lift or nose-diving.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosVehicles
 *
 * check-chaos-vehicle-aerodynamics
 */
/**
 * @begin check-chaos-vehicle-aerodynamics
 * @summary Inspects drag coefficient, chassis frontal area, downforce coefficient, and COM height across active Chaos Vehicle components.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Vehicle aerodynamics audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedVehicles = 0;
int32 UnstableConfigCount = 0;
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
		FChaosVehicleAeroConfig Aero = ChaosVehicleDebug::GetAeroAndMassConfig(Veh);
		bool bNegativeDrag = Aero.DragCoefficient < 0.0f || Aero.ChassisArea <= 0.0f;
		bool bPositiveLift = Aero.DownforceCoefficient < -0.1f;
		bool bHighCom = Aero.CenterOfMassOffset.Z > 80.0f;

		if (bNegativeDrag || bPositiveLift || bHighCom)
		{
			UnstableConfigCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("dragCoefficient", Aero.DragCoefficient);
			Item.SetNumberField("downforceCoefficient", Aero.DownforceCoefficient);
			Item.SetNumberField("chassisArea", Aero.ChassisArea);
			Item.SetNumberField("comOffsetZ", Aero.CenterOfMassOffset.Z);
			FlaggedVehicles.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedVehicles", AuditedVehicles);
Report.SetNumberField("unstableConfigCount", UnstableConfigCount);
Report.SetArrayField("flaggedVehicles", FlaggedVehicles);

if (UnstableConfigCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Vehicles with invalid drag, aerodynamic lift, or high center-of-mass offsets.", UnstableConfigCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited aerodynamics and COM configuration cleanly across {} Chaos Vehicles.", AuditedVehicles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

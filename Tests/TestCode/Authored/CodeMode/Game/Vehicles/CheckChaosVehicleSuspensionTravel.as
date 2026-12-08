/**
 * @version v1
 * @summary Audits Chaos wheeled vehicles for bottomed-out or fully-extended suspension travel and missing wheel raycast ground contacts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosVehicles
 *
 * check-chaos-vehicle-suspension-travel
 */
/**
 * @begin check-chaos-vehicle-suspension-travel
 * @summary Inspects UChaosWheeledVehicleMovementComponent per-wheel suspension compression ratios and raycast hit states across live vehicles.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Vehicle suspension travel audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedVehicles = 0;
int32 BottomedOutWheels = 0;
int32 AirborneVehicles = 0;
FJsonArray Anomalies;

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
		TArray<FChaosWheelSuspensionState> WheelStates;
		ChaosVehicleDebug::GetWheelSuspensionStates(Veh, WheelStates);

		int32 GroundedCount = 0;
		int32 BottomedCount = 0;
		for (int32 WheelIdx = 0; WheelIdx < WheelStates.Num(); ++WheelIdx)
		{
			FChaosWheelSuspensionState Ws = WheelStates[WheelIdx];
			if (Ws.bInContact)
			{
				GroundedCount++;
			}
			if (Ws.CompressionRatio >= 0.98f)
			{
				BottomedCount++;
				BottomedOutWheels++;
			}
		}

		if (GroundedCount == 0 && WheelStates.Num() > 0)
		{
			AirborneVehicles++;
		}

		if (BottomedCount > 0 || (GroundedCount == 0 && WheelStates.Num() > 0))
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("wheelCount", WheelStates.Num());
			Item.SetNumberField("groundedWheels", GroundedCount);
			Item.SetNumberField("bottomedOutWheels", BottomedCount);
			Anomalies.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedVehicles", AuditedVehicles);
Report.SetNumberField("bottomedOutWheels", BottomedOutWheels);
Report.SetNumberField("airborneVehicles", AirborneVehicles);
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Vehicles with bottomed-out suspension ({} wheels) or zero ground contact.", Anomalies.Num(), BottomedOutWheels);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited suspension travel and raycast contact cleanly across {} Chaos Vehicles.", AuditedVehicles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Audits parked or unoccupied Chaos Vehicles for active sleep state and replication frequency to prevent idle vehicle fleets from draining CPU.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosVehicles
 *
 * check-chaos-vehicle-net-sleep-state
 */
/**
 * @begin check-chaos-vehicle-net-sleep-state
 * @summary Inspects parked Chaos Vehicle awake status, speed, and net update frequency to catch idle vehicles that fail to enter physics sleep.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Vehicle sleep and replication audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 ParkedVehicles = 0;
int32 AwakeParkedCount = 0;
FJsonArray AwakeParkedList;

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

		FChaosVehicleSleepAudit SleepInfo = ChaosVehicleDebug::GetVehicleSleepAudit(Veh);
		if (SleepInfo.bHasDriver || SleepInfo.SpeedCmPerSec > 5.0f)
		{
			continue;
		}

		ParkedVehicles++;
		float32 NetFreq = Actor.GetNetUpdateFrequency();
		if (!SleepInfo.bIsPhysicsAsleep || (Actor.GetIsReplicated() && NetFreq > 30.0f))
		{
			AwakeParkedCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetBoolField("isPhysicsAsleep", SleepInfo.bIsPhysicsAsleep);
			Item.SetBoolField("sleepEnabled", SleepInfo.bSleepEnabled);
			Item.SetNumberField("netUpdateFrequency", NetFreq);
			Item.SetNumberField("idleDurationSec", SleepInfo.IdleDurationSeconds);
			AwakeParkedList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("parkedVehicles", ParkedVehicles);
Report.SetNumberField("awakeOrHighFreqParkedCount", AwakeParkedCount);
Report.SetArrayField("flaggedVehicles", AwakeParkedList);

if (AwakeParkedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} parked Chaos Vehicles still awake in Chaos or replicating above 30 Hz.", AwakeParkedCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} parked Chaos Vehicles are sleeping with appropriate network update rates.", ParkedVehicles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Audits Chaos Vehicle engine RPM, redline saturation, and transmission gear selection to detect vehicles stuck in neutral or failing to shift.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosVehicles
 *
 * inspect-chaos-vehicle-engine-gear-state
 */
/**
 * @begin inspect-chaos-vehicle-engine-gear-state
 * @summary Inspects engine RPM, max RPM, current gear, target gear, and throttle input on active UChaosWheeledVehicleMovementComponent instances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Vehicle engine RPM and transmission audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedVehicles = 0;
int32 DrivetrainIssues = 0;
FJsonArray IssueList;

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
		FChaosVehicleDrivetrainState Drive = ChaosVehicleDebug::GetDrivetrainState(Veh);
		bool bRedlining = Drive.MaxRpm > 0.0f && (Drive.EngineRpm / Drive.MaxRpm) >= 0.98f;
		bool bStuckInNeutral = Drive.ThrottleInput > 0.5f && Drive.CurrentGear == 0 && !Drive.bIsChangingGear;
		bool bInvalidRpm = Drive.EngineRpm < 0.0f || Drive.MaxRpm <= 0.0f;

		if (bRedlining || bStuckInNeutral || bInvalidRpm)
		{
			DrivetrainIssues++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("engineRpm", Drive.EngineRpm);
			Item.SetNumberField("maxRpm", Drive.MaxRpm);
			Item.SetNumberField("currentGear", Drive.CurrentGear);
			Item.SetNumberField("throttleInput", Drive.ThrottleInput);
			Item.SetBoolField("redlining", bRedlining);
			Item.SetBoolField("stuckInNeutral", bStuckInNeutral);
			IssueList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedVehicles", AuditedVehicles);
Report.SetNumberField("drivetrainIssues", DrivetrainIssues);
Report.SetArrayField("issues", IssueList);

if (DrivetrainIssues > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Chaos Vehicles with redline saturation, invalid RPM bounds, or stuck neutral gears.", DrivetrainIssues);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Engine RPM and transmission states verified cleanly across {} Chaos Vehicles.", AuditedVehicles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

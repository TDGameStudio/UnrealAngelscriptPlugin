/**
 * @version v1
 * @summary Audits vehicle and rider camera booms and active CameraComponents to catch dual-active cameras or broken boom handoffs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:Camera
 *
 * check-vehicle-camera-boom-handoff
 */
/**
 * @begin check-vehicle-camera-boom-handoff
 * @summary Checks Vehicle-tagged actors and their attached riders for multiple simultaneously active UCameraComponents or collapsed USpringArmComponents.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for vehicle camera boom handoff audit.");
}

const float32 MinVehicleArmLengthCm = 120.0f;

TArray<AActor> Vehicles;
GetAllActorsOfClassWithTag(FName("Vehicle"), Vehicles);

FJsonArray HandoffIssues;
int32 AuditedVehicles = 0;

for (int32 i = 0; i < Vehicles.Num(); ++i)
{
	AActor Vehicle = Vehicles[i];
	if (Vehicle == nullptr)
	{
		continue;
	}

	AuditedVehicles += 1;
	TArray<UCameraComponent> VehicleCams;
	Vehicle.GetComponentsByClass(VehicleCams);

	int32 ActiveVehicleCams = 0;
	for (int32 c = 0; c < VehicleCams.Num(); ++c)
	{
		if (VehicleCams[c] != nullptr && VehicleCams[c].IsActive())
		{
			ActiveVehicleCams += 1;
		}
	}

	TArray<USpringArmComponent> Booms;
	Vehicle.GetComponentsByClass(Booms);
	bool bCollapsedBoom = false;
	float32 ShortestArmCm = 99999.0f;
	for (int32 b = 0; b < Booms.Num(); ++b)
	{
		if (Booms[b] != nullptr)
		{
			if (Booms[b].TargetArmLength < ShortestArmCm)
			{
				ShortestArmCm = Booms[b].TargetArmLength;
			}
			if (Booms[b].TargetArmLength < MinVehicleArmLengthCm)
			{
				bCollapsedBoom = true;
			}
		}
	}

	TArray<AActor> AllWorldActors;
	GetAllActorsOfClass(AllWorldActors);
	TArray<AActor> AttachedRiders;
	for (int32 wi = 0; wi < AllWorldActors.Num(); ++wi)
	{
		if (AllWorldActors[wi] != nullptr && AllWorldActors[wi].GetAttachParentActor() == Vehicle)
		{
			AttachedRiders.Add(AllWorldActors[wi]);
		}
	}
	int32 ActiveRiderCams = 0;
	for (int32 r = 0; r < AttachedRiders.Num(); ++r)
	{
		if (AttachedRiders[r] == nullptr)
		{
			continue;
		}
		TArray<UCameraComponent> RiderCams;
		AttachedRiders[r].GetComponentsByClass(RiderCams);
		for (int32 rc = 0; rc < RiderCams.Num(); ++rc)
		{
			if (RiderCams[rc] != nullptr && RiderCams[rc].IsActive())
			{
				ActiveRiderCams += 1;
			}
		}
	}

	bool bDualActiveCamera = (ActiveVehicleCams > 0 && ActiveRiderCams > 0);
	bool bMultipleVehicleCams = (ActiveVehicleCams > 1);
	bool bNoActiveCameraWithDriver = (AttachedRiders.Num() > 0 && ActiveVehicleCams == 0 && ActiveRiderCams == 0);

	if (bDualActiveCamera || bMultipleVehicleCams || bNoActiveCameraWithDriver || bCollapsedBoom)
	{
		FJsonObject Entry;
		Entry.SetStringField("vehicle", Vehicle.GetActorNameOrLabel());
		Entry.SetNumberField("activeVehicleCams", ActiveVehicleCams);
		Entry.SetNumberField("activeRiderCams", ActiveRiderCams);
		Entry.SetNumberField("shortestArmLengthCm", (Booms.Num() > 0) ? ShortestArmCm : 0.0f);
		Entry.SetBoolField("dualActiveCamera", bDualActiveCamera);
		Entry.SetBoolField("noActiveCameraWithDriver", bNoActiveCameraWithDriver);
		Entry.SetBoolField("collapsedBoom", bCollapsedBoom);
		HandoffIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("auditedVehicles", AuditedVehicles);
Report.SetNumberField("handoffIssueCount", HandoffIssues.Num());
Report.SetArrayField("handoffIssues", HandoffIssues);

if (HandoffIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Vehicle camera boom handoff audit flagged {} camera conflicts across {} vehicles.", HandoffIssues.Num(), AuditedVehicles);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Vehicle camera boom handoff audit passed across {} vehicles.", AuditedVehicles);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

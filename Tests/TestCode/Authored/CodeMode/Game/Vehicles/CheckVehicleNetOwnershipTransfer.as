/**
 * @version v1
 * @summary Audits networked vehicle and mount actors for replication ownership, NetRole, and NetUpdateFrequency consistency during boarding and exit.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:Networking
 *
 * check-vehicle-net-ownership-transfer
 */
/**
 * @begin check-vehicle-net-ownership-transfer
 * @summary Inspects occupied and unoccupied Vehicle-tagged pawns to verify that driver boarding transfers GetOwner() cleanly and exit clears stale ownership.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for vehicle replication ownership transfer audit.");
}

const float32 MinOccupiedNetUpdateHz = 30.0f;

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

int32 VehiclesAudited = 0;
FJsonArray OwnershipIssues;

for (int32 i = 0; i < Pawns.Num(); ++i)
{
	APawn Vehicle = Pawns[i];
	if (Vehicle == nullptr || (!Vehicle.ActorHasTag(FName("Vehicle")) && !Vehicle.ActorHasTag(FName("Mount"))))
	{
		continue;
	}

	VehiclesAudited += 1;
	AController VehicleCtrl = Vehicle.GetController();
	AActor VehicleOwner = Vehicle.GetOwner();
	TArray<AActor> AllWorldActors;
	GetAllActorsOfClass(AllWorldActors);
	TArray<AActor> Attached;
	for (int32 wi = 0; wi < AllWorldActors.Num(); ++wi)
	{
		if (AllWorldActors[wi] != nullptr && AllWorldActors[wi].GetAttachParentActor() == Vehicle)
		{
			Attached.Add(AllWorldActors[wi]);
		}
	}

	bool bHasDriverController = (VehicleCtrl != nullptr);
	bool bOwnerMismatchWithController = (bHasDriverController && VehicleOwner != VehicleCtrl);
	bool bStaleOwnerWhenEmpty = (!bHasDriverController && Attached.Num() == 0 && VehicleOwner != nullptr);
	bool bLowUpdateFreqWhileDriven = (bHasDriverController && Vehicle.GetNetUpdateFrequency() < MinOccupiedNetUpdateHz);
	bool bNonReplicatedDrivenVehicle = (bHasDriverController && Vehicle.GetRemoteRole() == ENetRole::ROLE_None);

	if (bOwnerMismatchWithController || bStaleOwnerWhenEmpty || bLowUpdateFreqWhileDriven || bNonReplicatedDrivenVehicle)
	{
		FJsonObject Entry;
		Entry.SetStringField("vehicle", Vehicle.GetActorNameOrLabel());
		Entry.SetStringField("controller", (VehicleCtrl != nullptr) ? VehicleCtrl.GetActorNameOrLabel() : "<None>");
		Entry.SetStringField("owner", (VehicleOwner != nullptr) ? VehicleOwner.GetActorNameOrLabel() : "<None>");
		Entry.SetNumberField("localRole", int32(Vehicle.GetLocalRole()));
		Entry.SetNumberField("remoteRole", int32(Vehicle.GetRemoteRole()));
		Entry.SetNumberField("netUpdateHz", Vehicle.GetNetUpdateFrequency());
		Entry.SetBoolField("ownerMismatchWithController", bOwnerMismatchWithController);
		Entry.SetBoolField("staleOwnerWhenEmpty", bStaleOwnerWhenEmpty);
		Entry.SetBoolField("lowUpdateFreqWhileDriven", bLowUpdateFreqWhileDriven);
		Entry.SetBoolField("nonReplicatedDrivenVehicle", bNonReplicatedDrivenVehicle);
		OwnershipIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("netMode", int32(World.GetNetMode()));
Report.SetNumberField("vehiclesAudited", VehiclesAudited);
Report.SetNumberField("ownershipIssueCount", OwnershipIssues.Num());
Report.SetArrayField("ownershipIssues", OwnershipIssues);

if (OwnershipIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Vehicle replication ownership audit found {} ownership or net-frequency mismatches across {} vehicles.", OwnershipIssues.Num(), VehiclesAudited);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Vehicle replication ownership transfer audit passed across {} vehicles.", VehiclesAudited);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

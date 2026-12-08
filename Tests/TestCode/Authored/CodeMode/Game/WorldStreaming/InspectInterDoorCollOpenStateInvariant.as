/**
 * @version v1
 * @summary Audits interactive door actors to ensure their open or closed state tag agrees with their primitive mesh collision enabled state.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-inter-door-coll-open-state-invariant
 */
/**
 * @begin inspect-inter-door-coll-open-state-invariant
 * @summary Checks InteractiveDoor actors tagged State:Open or State:Closed against UPrimitiveComponent collision enabled flags to catch invisible wall bugs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for interactive door state invariant audit.");
}

TArray<AActor> Doors;
GetAllActorsOfClassWithTag(FName("InteractiveDoor"), Doors);

int32 OpenDoors = 0;
int32 ClosedDoors = 0;
int32 ViolationCount = 0;
FJsonArray Violations;

for (int32 Idx = 0; Idx < Doors.Num(); ++Idx)
{
	AActor Door = Doors[Idx];
	if (Door == nullptr)
	{
		continue;
	}

	bool bTaggedOpen = Door.ActorHasTag(FName("State:Open"));
	bool bTaggedClosed = Door.ActorHasTag(FName("State:Closed"));

	TArray<UStaticMeshComponent> Meshes;
	Door.GetComponentsByClass(Meshes);

	bool bHasBlockingMesh = false;
	for (int32 MeshIdx = 0; MeshIdx < Meshes.Num(); ++MeshIdx)
	{
		UStaticMeshComponent Mesh = Meshes[MeshIdx];
		if (Mesh == nullptr)
		{
			continue;
		}
		ECollisionEnabled CollMode = Mesh.GetCollisionEnabled();
		if (CollMode == ECollisionEnabled::QueryAndPhysics || CollMode == ECollisionEnabled::PhysicsOnly)
		{
			bHasBlockingMesh = true;
			break;
		}
	}

	if (bTaggedOpen)
	{
		OpenDoors += 1;
	}
	if (bTaggedClosed)
	{
		ClosedDoors += 1;
	}

	FString Issue = "";
	if (bTaggedOpen && bTaggedClosed)
	{
		Issue = "mutually-exclusive-open-and-closed-tags";
	}
	else if (bTaggedClosed && !bHasBlockingMesh)
	{
		Issue = "closed-door-missing-blocking-collision";
	}
	else if (bTaggedOpen && Door.IsHidden() && bHasBlockingMesh)
	{
		Issue = "hidden-open-door-retains-blocking-collision";
	}

	if (Issue.Len() > 0)
	{
		ViolationCount += 1;
		FJsonObject Item;
		Item.SetStringField("door", Door.GetActorNameOrLabel());
		Item.SetBoolField("taggedOpen", bTaggedOpen);
		Item.SetBoolField("taggedClosed", bTaggedClosed);
		Item.SetBoolField("hasBlockingMesh", bHasBlockingMesh);
		Item.SetStringField("issue", Issue);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalInteractiveDoors", Doors.Num());
Report.SetNumberField("openDoors", OpenDoors);
Report.SetNumberField("closedDoors", ClosedDoors);
Report.SetNumberField("violationCount", ViolationCount);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Interactive door invariant audit: {} state/collision violations across {} doors.", ViolationCount, Doors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

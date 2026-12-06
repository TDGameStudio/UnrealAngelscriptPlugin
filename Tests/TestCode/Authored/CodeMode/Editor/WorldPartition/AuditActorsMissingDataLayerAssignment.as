/**
 * @version v1
 * @summary Audits loaded scene actors that are not assigned to any DataLayer instance in an open-world map.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-actors-missing-data-layer-assignment
 */
/**
 * @begin audit-actors-missing-data-layer-assignment
 * @summary Iterates loaded AStaticMeshActor instances and checks HasDataLayers() to report uncategorized actors missing DataLayer organization.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for missing DataLayer audit.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray UnassignedActors;
int32 AssignedCount = 0;
int32 IgnoredHiddenCount = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr)
	{
		continue;
	}

	if (MeshActor.IsHidden())
	{
		IgnoredHiddenCount += 1;
		continue;
	}

	TArray<const UDataLayerInstance> Layers = MeshActor.GetDataLayerInstances();
	if (Layers.Num() > 0)
	{
		AssignedCount += 1;
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("label", MeshActor.GetActorNameOrLabel());
	Entry.SetStringField("path", MeshActor.GetPathName());
	FVector Loc = MeshActor.GetActorLocation();
	Entry.SetNumberField("x", Loc.X);
	Entry.SetNumberField("y", Loc.Y);
	Entry.SetNumberField("z", Loc.Z);
	UnassignedActors.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("totalStaticMeshActors", MeshActors.Num());
Report.SetNumberField("assignedToDataLayerCount", AssignedCount);
Report.SetNumberField("ignoredHiddenCount", IgnoredHiddenCount);
Report.SetNumberField("missingDataLayerCount", UnassignedActors.Num());
Report.SetArrayField("unassignedActors", UnassignedActors);

if (UnassignedActors.Num() > 0)
{
	Warning(f"Found {UnassignedActors.Num()} visible StaticMeshActors missing DataLayer assignments.");
}
else
{
	Log(f"All {AssignedCount} visible StaticMeshActors are assigned to at least one DataLayer.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

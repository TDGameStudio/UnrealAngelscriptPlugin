/**
 * @version v1
 * @summary Batch-disables bVisibleInRayTracing on untagged micro-clutter static mesh actors under 20 cm radius to shrink TLAS overhead.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * disable-ray-tracing-visibility-on-micro-clutter
 */
/**
 * @begin disable-ray-tracing-visibility-on-micro-clutter
 * @summary Clears bVisibleInRayTracing with Undo support on level static mesh components under 20 cm radius unless tagged KeepInRayTracing.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 MicroClutterMaxRadiusCm = 20.0f;
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray ModifiedActors;
int32 SkippedProtectedCount = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	UStaticMeshComponent MeshComp = Actor.StaticMeshComponent;
	if (MeshComp == nullptr || !MeshComp.bVisibleInRayTracing)
	{
		continue;
	}

	float32 RadiusCm = MeshComp.Bounds.SphereRadius;
	if (RadiusCm <= 0.0f || RadiusCm >= MicroClutterMaxRadiusCm)
	{
		continue;
	}

	if (Actor.ActorHasTag(n"KeepInRayTracing"))
	{
		SkippedProtectedCount += 1;
		continue;
	}

	MeshComp.Modify();
	MeshComp.bVisibleInRayTracing = false;

	FJsonObject Entry;
	Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("boundsRadiusCm", RadiusCm);
	ModifiedActors.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("microClutterMaxRadiusCm", MicroClutterMaxRadiusCm);
Report.SetNumberField("disabledCount", ModifiedActors.Num());
Report.SetNumberField("skippedProtectedCount", SkippedProtectedCount);
Report.SetArrayField("modifiedActors", ModifiedActors);

Log(f"Disabled bVisibleInRayTracing on {ModifiedActors.Num()} micro-clutter meshes (preserved {SkippedProtectedCount} tagged actors).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

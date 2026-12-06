/**
 * @version v1
 * @summary Audits placed static mesh components in the active level that set bDisallowNanite to true and force fallback mesh rendering.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-nanite-disallow-flag-on-level-instances
 */
/**
 * @begin audit-nanite-disallow-flag-on-level-instances
 * @summary Scans UStaticMeshComponents in the active world for bDisallowNanite overrides and reports affected actors and asset paths.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray DisallowedInstances;
int32 InspectedComponents = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UStaticMeshComponent> MeshComps;
	Actor.GetComponentsByClass(MeshComps);

	for (int32 CompIdx = 0; CompIdx < MeshComps.Num(); ++CompIdx)
	{
		UStaticMeshComponent MeshComp = MeshComps[CompIdx];
		if (MeshComp == nullptr || MeshComp.StaticMesh == nullptr)
		{
			continue;
		}

		InspectedComponents += 1;
		if (MeshComp.bDisallowNanite)
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", MeshComp.GetName());
			Entry.SetStringField("meshPath", MeshComp.StaticMesh.GetPathName());
			Entry.SetNumberField("boundsRadiusCm", MeshComp.Bounds.SphereRadius);
			DisallowedInstances.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedStaticMeshComponents", InspectedComponents);
Report.SetNumberField("disallowedNaniteCount", DisallowedInstances.Num());
Report.SetArrayField("disallowedInstances", DisallowedInstances);

if (DisallowedInstances.Num() > 0)
{
	Warning(f"Found {DisallowedInstances.Num()} static mesh components with bDisallowNanite enabled in {World.GetName()}.");
}
else
{
	Log(f"No bDisallowNanite overrides found across {InspectedComponents} static mesh components.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Audits tiny static mesh props in the active level that remain visible in Ray Tracing and bloat TLAS build and BVH traversal cost.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-small-props-visible-in-ray-tracing
 */
/**
 * @begin audit-small-props-visible-in-ray-tracing
 * @summary Scans level static mesh components with bounding radius under 25 cm that still have bVisibleInRayTracing enabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 MicroPropRadiusCm = 25.0f;
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray MicroPropRtOffenders;
int32 InspectedRtProps = 0;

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

	InspectedRtProps += 1;
	float32 RadiusCm = MeshComp.Bounds.SphereRadius;
	if (RadiusCm > 0.0f && RadiusCm < MicroPropRadiusCm)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("boundsRadiusCm", RadiusCm);
		Entry.SetBoolField("castShadow", MeshComp.CastShadow);
		if (MeshComp.StaticMesh != nullptr)
		{
			Entry.SetStringField("meshPath", MeshComp.StaticMesh.GetPathName());
		}
		MicroPropRtOffenders.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedRtStaticMeshes", InspectedRtProps);
Report.SetNumberField("microPropRadiusThresholdCm", MicroPropRadiusCm);
Report.SetNumberField("microPropRtOffenderCount", MicroPropRtOffenders.Num());
Report.SetArrayField("offenders", MicroPropRtOffenders);

if (MicroPropRtOffenders.Num() > 0)
{
	Warning(f"Found {MicroPropRtOffenders.Num()} tiny props (< {MicroPropRadiusCm} cm) still visible in Ray Tracing TLAS.");
}
else
{
	Log(f"No micro-props under {MicroPropRadiusCm} cm are contributing unnecessarily to Ray Tracing TLAS.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

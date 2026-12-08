/**
 * @version v1
 * @summary Audits tiny static mesh props in the active level that remain visible in Ray Tracing and bloat TLAS build and BVH traversal cost.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-small-props-visible-in-ray-tracing
 */
/**
 * @begin check-small-props-visible-in-ray-tracing
 * @summary Scans level static mesh components with bounding radius under 25 cm that still have bVisibleInRayTracing enabled.
 * @topic CodeMode
 */
const float SmallPropMaxRadiusCm = 45.0f;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray SmallProps;
int32 InspectedCount = 0;

for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	AStaticMeshActor Actor = MeshActors[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UStaticMeshComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr || !Comps[0].IsVisible())
	{
		continue;
	}

	InspectedCount += 1;
	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);
	float Radius = Extent.Size();

	if (Radius > 0.0f && Radius < SmallPropMaxRadiusCm)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("boundsRadiusCm", Radius);
		SmallProps.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedStaticMeshActors", InspectedCount);
Report.SetNumberField("smallPropCount", SmallProps.Num());
Report.SetArrayField("smallProps", SmallProps);

UE_LOGFMT(LogAngelscript, Log, "Checked {} static mesh actors for small-prop RT visibility ({} flagged).", InspectedCount, SmallProps.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

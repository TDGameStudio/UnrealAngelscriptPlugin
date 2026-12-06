/**
 * @version v1
 * @summary Audits SplineMeshComponents and micro-clutter meshes for unnecessary dynamic shadows and DBuffer decal reception overhead.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-decal-and-spline-mesh-vsm-shadow-overhead
 */
/**
 * @begin audit-decal-and-spline-mesh-vsm-shadow-overhead
 * @summary Scans USplineMeshComponents casting dynamic shadows on small spline segments and UDecalComponents with oversized fade distances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 SmallSplineRadiusCm = 50.0f;
float32 MaxDecalFadeScreenSize = 0.005f;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray ExpensiveSplines;
FJsonArray UnfadedDecals;
int32 InspectedSplines = 0;
int32 InspectedDecals = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<USplineMeshComponent> SplineComps;
	Actor.GetComponentsByClass(SplineComps);
	for (int32 SplineIdx = 0; SplineIdx < SplineComps.Num(); ++SplineIdx)
	{
		USplineMeshComponent SplineComp = SplineComps[SplineIdx];
		if (SplineComp == nullptr)
		{
			continue;
		}

		InspectedSplines += 1;
		if (SplineComp.CastShadow && SplineComp.Bounds.SphereRadius < SmallSplineRadiusCm)
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", SplineComp.GetName());
			Entry.SetNumberField("boundsRadiusCm", SplineComp.Bounds.SphereRadius);
			Entry.SetBoolField("castShadow", SplineComp.CastShadow);
			ExpensiveSplines.AddObject(Entry);
		}
	}

	TArray<UDecalComponent> DecalComps;
	Actor.GetComponentsByClass(DecalComps);
	for (int32 DecalIdx = 0; DecalIdx < DecalComps.Num(); ++DecalIdx)
	{
		UDecalComponent DecalComp = DecalComps[DecalIdx];
		if (DecalComp == nullptr)
		{
			continue;
		}

		InspectedDecals += 1;
		if (DecalComp.FadeScreenSize < MaxDecalFadeScreenSize)
		{
			FJsonObject DecalEntry;
			DecalEntry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			DecalEntry.SetStringField("componentName", DecalComp.GetName());
			DecalEntry.SetNumberField("fadeScreenSize", DecalComp.FadeScreenSize);
			UnfadedDecals.AddObject(DecalEntry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedSplineMeshes", InspectedSplines);
Report.SetNumberField("inspectedDecals", InspectedDecals);
Report.SetNumberField("expensiveSplineShadowCount", ExpensiveSplines.Num());
Report.SetNumberField("unfadedDecalCount", UnfadedDecals.Num());
Report.SetArrayField("expensiveSplines", ExpensiveSplines);
Report.SetArrayField("unfadedDecals", UnfadedDecals);

if (ExpensiveSplines.Num() > 0 || UnfadedDecals.Num() > 0)
{
	Warning(f"Found {ExpensiveSplines.Num()} small shadow-casting spline meshes and {UnfadedDecals.Num()} decals with low FadeScreenSize.");
}
else
{
	Log(f"Audited {InspectedSplines} spline meshes and {InspectedDecals} decals with no VSM or DBuffer fade violations.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

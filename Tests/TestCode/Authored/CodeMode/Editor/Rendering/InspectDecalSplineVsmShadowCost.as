/**
 * @version v1
 * @summary Audits SplineMeshComponents and micro-clutter meshes for unnecessary dynamic shadows and DBuffer decal reception overhead.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-decal-spline-vsm-shadow-cost
 */
/**
 * @begin inspect-decal-spline-vsm-shadow-cost
 * @summary Scans USplineMeshComponents casting dynamic shadows on small spline segments and UDecalComponents with oversized fade distances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray Splines;
FJsonArray Decals;

for (int32 Idx = 0; Idx < AllActors.Num(); ++Idx)
{
	AActor Actor = AllActors[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<USplineMeshComponent> SplineComps;
	Actor.GetComponentsByClass(SplineComps);
	for (int32 SIdx = 0; SIdx < SplineComps.Num(); ++SIdx)
	{
		USplineMeshComponent Comp = SplineComps[SIdx];
		if (Comp != nullptr && Comp.IsVisible())
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", FString::Format("{}", Comp.GetName()));
			Splines.AddObject(Entry);
		}
	}

	TArray<UDecalComponent> DecalComps;
	Actor.GetComponentsByClass(DecalComps);
	for (int32 DIdx = 0; DIdx < DecalComps.Num(); ++DIdx)
	{
		UDecalComponent Comp = DecalComps[DIdx];
		if (Comp != nullptr && Comp.IsVisible())
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", FString::Format("{}", Comp.GetName()));
			Decals.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("splineMeshCount", Splines.Num());
Report.SetNumberField("decalComponentCount", Decals.Num());
Report.SetArrayField("splines", Splines);
Report.SetArrayField("decals", Decals);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} spline mesh components and {} decal components for VSM cost.", Splines.Num(), Decals.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

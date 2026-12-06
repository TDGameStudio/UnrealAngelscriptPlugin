/**
 * @version v1
 * @summary Batch assigns a distance-appropriate FadeScreenSize to DecalActors lacking screen-size culling to reduce overdraw.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * batch-set-decal-fade-screen-size
 */
/**
 * @begin batch-set-decal-fade-screen-size
 * @summary Calls Modify() on DecalComponents with FadeScreenSize <= 0.001 and applies a conservative default fade threshold.
 * @topic CodeMode
 */
const float MinExistingFade = 0.001;
const float SmallDecalFade = 0.02;
const float LargeDecalFade = 0.008;
const float LargeDecalRadiusThreshold = 300.0;

TArray<ADecalActor> Decals;
GetAllActorsOfClass(Decals);

int32 UpdatedCount = 0;
FJsonArray UpdatedDecals;

for (int32 Index = 0; Index < Decals.Num(); ++Index)
{
	ADecalActor DecalActor = Decals[Index];
	if (DecalActor == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	DecalActor.GetActorBounds(false, Origin, Extent);
	float BoundRadius = Extent.Size();

	TArray<UDecalComponent> Comps;
	DecalActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UDecalComponent DecalComp = Comps[CompIdx];
		if (DecalComp == nullptr || DecalComp.FadeScreenSize > MinExistingFade)
		{
			continue;
		}

		float TargetFade = BoundRadius >= LargeDecalRadiusThreshold ? LargeDecalFade : SmallDecalFade;
		DecalActor.Modify();
		DecalComp.Modify();
		DecalComp.SetFadeScreenSize(TargetFade);
		UpdatedCount += 1;

		FJsonObject Entry;
		Entry.SetStringField("actor", DecalActor.GetActorNameOrLabel());
		Entry.SetNumberField("boundRadiusCm", BoundRadius);
		Entry.SetNumberField("assignedFadeScreenSize", TargetFade);
		UpdatedDecals.AddObject(Entry);
	}
}

Log(f"Assigned FadeScreenSize on {UpdatedCount} of {Decals.Num()} DecalActors.");

FJsonObject Report;
Report.SetNumberField("totalDecalActors", Decals.Num());
Report.SetNumberField("updatedCount", UpdatedCount);
Report.SetArrayField("updatedDecals", UpdatedDecals);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

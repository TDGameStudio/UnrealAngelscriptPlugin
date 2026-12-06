/**
 * @version v1
 * @summary Audits shadow-casting SkeletalMeshComponents in the active level for inflated BoundsScale values that bloat Virtual Shadow Map page coverage.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detect-skinned-meshes-casting-vsm-without-bounds-padding
 */
/**
 * @begin detect-skinned-meshes-casting-vsm-without-bounds-padding
 * @summary Inspects shadow-casting USkeletalMeshComponents for BoundsScale above 2.5 or missing fixed skeletal bounds on large meshes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 MaxBoundsScaleBudget = 2.5f;
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray InflatedSkelComps;
int32 ShadowSkelCount = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Actor.GetComponentsByClass(SkelComps);

	for (int32 CompIdx = 0; CompIdx < SkelComps.Num(); ++CompIdx)
	{
		USkeletalMeshComponent SkelComp = SkelComps[CompIdx];
		if (SkelComp == nullptr || !SkelComp.CastShadow)
		{
			continue;
		}

		ShadowSkelCount += 1;
		bool bExcessiveBoundsScale = SkelComp.BoundsScale > MaxBoundsScaleBudget;
		bool bDynamicBoundsLarge = !SkelComp.bComponentUseFixedSkelBounds && SkelComp.Bounds.SphereRadius > 300.0f;

		if (bExcessiveBoundsScale || bDynamicBoundsLarge)
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", SkelComp.GetName());
			Entry.SetNumberField("boundsScale", SkelComp.BoundsScale);
			Entry.SetBoolField("useFixedSkelBounds", SkelComp.bComponentUseFixedSkelBounds);
			Entry.SetNumberField("worldBoundsRadiusCm", SkelComp.Bounds.SphereRadius);
			InflatedSkelComps.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("shadowCastingSkeletalComponents", ShadowSkelCount);
Report.SetNumberField("maxBoundsScaleBudget", MaxBoundsScaleBudget);
Report.SetNumberField("flaggedComponentCount", InflatedSkelComps.Num());
Report.SetArrayField("flaggedComponents", InflatedSkelComps);

if (InflatedSkelComps.Num() > 0)
{
	Warning(f"Flagged {InflatedSkelComps.Num()} shadow-casting SkeletalMeshComponents with inflated VSM bounds footprints.");
}
else
{
	Log(f"All {ShadowSkelCount} shadow-casting SkeletalMeshComponents have well-bounded VSM footprints.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

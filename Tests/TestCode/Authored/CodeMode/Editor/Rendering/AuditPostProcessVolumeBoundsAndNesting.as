/**
 * @version v1
 * @summary Detects nested bounded PostProcessVolumes where an enclosed inner volume has lower Priority than its enclosing outer volume.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-post-process-volume-bounds-and-nesting
 */
/**
 * @begin audit-post-process-volume-bounds-and-nesting
 * @summary Compares actor bounds of enabled bounded PostProcessVolumes to flag shadowed inner volumes that can never override their parent.
 * @topic CodeMode
 */
TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

TArray<APostProcessVolume> Bounded;
TArray<FVector> Origins;
TArray<FVector> Extents;

for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	APostProcessVolume Vol = Volumes[Index];
	if (Vol == nullptr || !Vol.bEnabled || Vol.bUnbound)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);
	Bounded.Add(Vol);
	Origins.Add(Origin);
	Extents.Add(Extent);
}

FJsonArray ShadowedInners;
for (int32 InnerIdx = 0; InnerIdx < Bounded.Num(); ++InnerIdx)
{
	FVector InnerMin = Origins[InnerIdx] - Extents[InnerIdx];
	FVector InnerMax = Origins[InnerIdx] + Extents[InnerIdx];

	for (int32 OuterIdx = 0; OuterIdx < Bounded.Num(); ++OuterIdx)
	{
		if (InnerIdx == OuterIdx)
		{
			continue;
		}

		FVector OuterMin = Origins[OuterIdx] - Extents[OuterIdx];
		FVector OuterMax = Origins[OuterIdx] + Extents[OuterIdx];

		bool bContained =
			InnerMin.X >= OuterMin.X && InnerMax.X <= OuterMax.X &&
			InnerMin.Y >= OuterMin.Y && InnerMax.Y <= OuterMax.Y &&
			InnerMin.Z >= OuterMin.Z && InnerMax.Z <= OuterMax.Z;

		if (bContained && Bounded[InnerIdx].Priority <= Bounded[OuterIdx].Priority)
		{
			FJsonObject Item;
			Item.SetStringField("innerVolume", Bounded[InnerIdx].GetActorNameOrLabel());
			Item.SetNumberField("innerPriority", Bounded[InnerIdx].Priority);
			Item.SetStringField("outerVolume", Bounded[OuterIdx].GetActorNameOrLabel());
			Item.SetNumberField("outerPriority", Bounded[OuterIdx].Priority);
			ShadowedInners.AddObject(Item);
		}
	}
}

if (ShadowedInners.Num() > 0)
{
	Warning(f"Found {ShadowedInners.Num()} nested PostProcessVolumes shadowed by an enclosing higher-or-equal priority volume.");
}
else
{
	Log(f"Checked {Bounded.Num()} bounded PostProcessVolumes; no priority-shadowed nested volumes found.");
}

FJsonObject Report;
Report.SetNumberField("boundedVolumeCount", Bounded.Num());
Report.SetNumberField("shadowedNestedCount", ShadowedInners.Num());
Report.SetArrayField("shadowedNestedVolumes", ShadowedInners);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

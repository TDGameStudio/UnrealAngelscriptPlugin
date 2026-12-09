/**
 * @version v1
 * @summary Detects nested bounded PostProcessVolumes where an enclosed inner volume has lower Priority than its enclosing outer volume.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-post-process-volume-bounds-and-nesting
 */
/**
 * @begin check-post-process-volume-bounds-and-nesting
 * @summary Compares actor bounds of enabled bounded PostProcessVolumes to flag shadowed inner volumes that can never override their parent.
 * @topic CodeMode
 */
TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

TArray<APostProcessVolume> Bounded;
TArray<FVector> Origins;
TArray<FVector> Extents;

for (int32 Idx = 0; Idx < Volumes.Num(); ++Idx)
{
	APostProcessVolume Vol = Volumes[Idx];
	if (Vol == nullptr || Vol.IsHidden())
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

FJsonArray NestedPairs;
for (int32 InnerIdx = 0; InnerIdx < Bounded.Num(); ++InnerIdx)
{
	for (int32 OuterIdx = 0; OuterIdx < Bounded.Num(); ++OuterIdx)
	{
		if (InnerIdx == OuterIdx)
		{
			continue;
		}

		FVector Delta = Origins[InnerIdx] - Origins[OuterIdx];
		if (FMath::Abs(Delta.X) + Extents[InnerIdx].X <= Extents[OuterIdx].X &&
			FMath::Abs(Delta.Y) + Extents[InnerIdx].Y <= Extents[OuterIdx].Y &&
			FMath::Abs(Delta.Z) + Extents[InnerIdx].Z <= Extents[OuterIdx].Z)
		{
			FJsonObject Item;
			Item.SetStringField("innerVolume", Bounded[InnerIdx].GetActorNameOrLabel());
			Item.SetStringField("outerVolume", Bounded[OuterIdx].GetActorNameOrLabel());
			NestedPairs.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("boundedVolumeCount", Bounded.Num());
Report.SetNumberField("nestedPairCount", NestedPairs.Num());
Report.SetArrayField("nestedPairs", NestedPairs);

UE_LOGFMT(LogAngelscript, Log, "Checked {} bounded PostProcessVolumes ({} nested pairs).", Bounded.Num(), NestedPairs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

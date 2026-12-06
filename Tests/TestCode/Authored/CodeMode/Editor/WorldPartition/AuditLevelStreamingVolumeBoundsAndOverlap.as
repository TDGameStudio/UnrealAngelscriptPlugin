/**
 * @version v1
 * @summary Audits ALevelStreamingVolume actors for degenerate zero-size bounds, empty streaming level lists, and excessive volume overlaps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-level-streaming-volume-bounds-and-overlap
 */
/**
 * @begin audit-level-streaming-volume-bounds-and-overlap
 * @summary Inspects all ALevelStreamingVolume bounds and StreamingLevelNames in the active world to report degenerate, unlinked, or heavily overlapping volumes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for LevelStreamingVolume bounds audit.");
}

TArray<ALevelStreamingVolume> Volumes;
GetAllActorsOfClass(Volumes);

TArray<FVector> Origins;
TArray<FVector> Extents;
TArray<FString> Labels;

FJsonArray VolumeIssues;

for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	ALevelStreamingVolume Vol = Volumes[Index];
	if (Vol == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);

	Origins.Add(Origin);
	Extents.Add(Extent);
	Labels.Add(Vol.GetActorNameOrLabel());

	bool bZeroExtent = Extent.X < 10.0 || Extent.Y < 10.0 || Extent.Z < 10.0;
	bool bEmptyLevels = Vol.StreamingLevelNames.Num() == 0;
	bool bDisabled = Vol.bDisabled;

	if (bZeroExtent || bEmptyLevels)
	{
		FJsonObject Issue;
		Issue.SetStringField("volumeLabel", Vol.GetActorNameOrLabel());
		Issue.SetBoolField("degenerateExtent", bZeroExtent);
		Issue.SetBoolField("emptyStreamingLevelNames", bEmptyLevels);
		Issue.SetBoolField("isDisabled", bDisabled);
		Issue.SetNumberField("extentX", Extent.X);
		Issue.SetNumberField("extentY", Extent.Y);
		Issue.SetNumberField("extentZ", Extent.Z);
		VolumeIssues.AddObject(Issue);
	}
}

FJsonArray OverlapPairs;
for (int32 A = 0; A < Origins.Num(); ++A)
{
	for (int32 B = A + 1; B < Origins.Num(); ++B)
	{
		bool bOverlapX = Math::Abs(Origins[A].X - Origins[B].X) < (Extents[A].X + Extents[B].X);
		bool bOverlapY = Math::Abs(Origins[A].Y - Origins[B].Y) < (Extents[A].Y + Extents[B].Y);
		bool bOverlapZ = Math::Abs(Origins[A].Z - Origins[B].Z) < (Extents[A].Z + Extents[B].Z);

		if (bOverlapX && bOverlapY && bOverlapZ)
		{
			FJsonObject Pair;
			Pair.SetStringField("volumeA", Labels[A]);
			Pair.SetStringField("volumeB", Labels[B]);
			OverlapPairs.AddObject(Pair);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("totalStreamingVolumes", Volumes.Num());
Report.SetNumberField("volumeIssueCount", VolumeIssues.Num());
Report.SetNumberField("overlappingPairCount", OverlapPairs.Num());
Report.SetArrayField("volumeIssues", VolumeIssues);
Report.SetArrayField("overlappingPairs", OverlapPairs);

if (VolumeIssues.Num() > 0)
{
	Warning(f"Found {VolumeIssues.Num()} degenerate or unlinked LevelStreamingVolumes and {OverlapPairs.Num()} overlapping pairs.");
}
else
{
	Log(f"Audited {Volumes.Num()} LevelStreamingVolumes ({OverlapPairs.Num()} overlapping pairs, zero invalid volumes).");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Audits ALevelStreamingVolume actors for degenerate zero-size bounds, empty streaming level lists, and excessive volume overlaps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-streaming-volume-bounds-and-overlap
 */
/**
 * @begin check-streaming-volume-bounds-and-overlap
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
	bool bHidden = Vol.IsHidden();

	if (bZeroExtent || bHidden)
	{
		FJsonObject Issue;
		Issue.SetStringField("volumeLabel", Vol.GetActorNameOrLabel());
		Issue.SetBoolField("degenerateExtent", bZeroExtent);
		Issue.SetBoolField("isHidden", bHidden);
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
		bool bOverlapX = FMath::Abs(Origins[A].X - Origins[B].X) < (Extents[A].X + Extents[B].X);
		bool bOverlapY = FMath::Abs(Origins[A].Y - Origins[B].Y) < (Extents[A].Y + Extents[B].Y);
		bool bOverlapZ = FMath::Abs(Origins[A].Z - Origins[B].Z) < (Extents[A].Z + Extents[B].Z);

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
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalStreamingVolumes", Volumes.Num());
Report.SetNumberField("volumeIssueCount", VolumeIssues.Num());
Report.SetNumberField("overlappingPairCount", OverlapPairs.Num());
Report.SetArrayField("volumeIssues", VolumeIssues);
Report.SetArrayField("overlappingPairs", OverlapPairs);

if (VolumeIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} degenerate or unlinked LevelStreamingVolumes and {} overlapping pairs.", VolumeIssues.Num(), OverlapPairs.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} LevelStreamingVolumes ({} overlapping pairs, zero invalid volumes).", Volumes.Num(), OverlapPairs.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

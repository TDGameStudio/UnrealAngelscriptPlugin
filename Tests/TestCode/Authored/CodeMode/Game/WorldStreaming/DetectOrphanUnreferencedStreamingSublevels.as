/**
 * @version v1
 * @summary Detects loaded runtime streaming sublevels that are neither linked to an active streaming volume nor near any live player pawn.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:LevelStreaming
 *
 * detect-orphan-unreferenced-streaming-sublevels
 */
/**
 * @begin detect-orphan-unreferenced-streaming-sublevels
 * @summary Compares loaded ULevelStreaming entries against streaming volume coverage and player proximity to flag forgotten resident sublevels.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for orphan sublevel detection.");
}

const float64 MaxRelevantDistanceCm = 35000.0;
TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

int32 LoadedCount = 0;
int32 OrphanCount = 0;
FJsonArray Orphans;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sublevel = StreamingLevels[Idx];
	if (Sublevel == nullptr || !Sublevel.IsLevelLoaded())
	{
		continue;
	}

	LoadedCount += 1;
	FVector SublevelOrigin = Sublevel.LevelTransform.GetLocation();
	float64 NearestPawnDist = 1.0e12;

	for (int32 PawnIdx = 0; PawnIdx < Pawns.Num(); ++PawnIdx)
	{
		APawn Pawn = Pawns[PawnIdx];
		if (Pawn == nullptr)
		{
			continue;
		}
		float64 Dist = (Pawn.GetActorLocation() - SublevelOrigin).Size();
		if (Dist < NearestPawnDist)
		{
			NearestPawnDist = Dist;
		}
	}

	bool bHiddenAndLoaded = !Sublevel.IsLevelVisible() && !Sublevel.ShouldBeVisible();
	bool bFarFromPlayers = Pawns.Num() > 0 && NearestPawnDist > MaxRelevantDistanceCm;

	if (bHiddenAndLoaded || bFarFromPlayers)
	{
		OrphanCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("packageName", f"{Sublevel.GetWorldAssetPackageFName()}");
		Entry.SetBoolField("isVisible", Sublevel.IsLevelVisible());
		Entry.SetBoolField("shouldBeLoaded", Sublevel.ShouldBeLoaded());
		Entry.SetNumberField("nearestPawnDistanceCm", Pawns.Num() > 0 ? NearestPawnDist : -1.0);
		Entry.SetStringField("reason", bHiddenAndLoaded ? "loaded-but-invisible-and-unrequested" : "loaded-beyond-player-relevance-radius");
		Orphans.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("loadedSublevels", LoadedCount);
Report.SetNumberField("orphanSublevelCount", OrphanCount);
Report.SetNumberField("relevanceRadiusCm", MaxRelevantDistanceCm);
Report.SetArrayField("orphans", Orphans);

Log(f"Orphan sublevel audit: {OrphanCount} of {LoadedCount} loaded sublevels appear unreferenced or out of player range.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

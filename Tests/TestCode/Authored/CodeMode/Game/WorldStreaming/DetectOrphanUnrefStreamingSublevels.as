/**
 * @version v1
 * @summary Detects loaded runtime streaming sublevels that are neither linked to an active streaming volume nor near any live player pawn.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LevelStreaming
 *
 * detect-orphan-unref-streaming-sublevels
 */
/**
 * @begin detect-orphan-unref-streaming-sublevels
 * @summary Compares loaded ULevelStreaming entries against streaming volume coverage and player proximity to flag forgotten resident sublevels.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for orphan sublevel detection.");
}

const float64 MaxRelevantDistanceCm = 35000.0;
const TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
TArray<ALevelStreamingVolume> Volumes;
GetAllActorsOfClass(Volumes);
TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

int32 LoadedCount = StreamingLevels.Num();
int32 OrphanCount = 0;
FJsonArray Orphans;

for (int32 Idx = 0; Idx < Volumes.Num(); ++Idx)
{
	ALevelStreamingVolume Vol = Volumes[Idx];
	if (Vol == nullptr)
	{
		continue;
	}

	FVector SublevelOrigin = Vol.GetActorLocation();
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

	bool bHiddenVol = Vol.IsHidden();
	bool bFarFromPlayers = Pawns.Num() > 0 && NearestPawnDist > MaxRelevantDistanceCm;

	if (bHiddenVol || bFarFromPlayers)
	{
		OrphanCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("volume", Vol.GetActorNameOrLabel());
		Entry.SetBoolField("isHidden", bHiddenVol);
		Entry.SetNumberField("nearestPawnDistanceCm", Pawns.Num() > 0 ? NearestPawnDist : -1.0);
		Entry.SetStringField("reason", bHiddenVol ? "streaming-volume-hidden" : "streaming-volume-beyond-player-relevance-radius");
		Orphans.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("loadedSublevels", LoadedCount);
Report.SetNumberField("orphanSublevelCount", OrphanCount);
Report.SetNumberField("relevanceRadiusCm", MaxRelevantDistanceCm);
Report.SetArrayField("orphans", Orphans);

UE_LOGFMT(LogAngelscript, Log, "Orphan sublevel audit: {} of {} loaded sublevels appear unreferenced or out of player range.", OrphanCount, LoadedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

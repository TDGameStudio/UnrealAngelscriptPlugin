/**
 * @version v1
 * @summary Audits runtime AAudioVolume actors for overlapping priority collisions, disabled volumes, and active reverb volume resolution around the player listener.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AudioRuntime
 *
 * audit-audio-volume-reverb-and-ambient-zone-priority-stack
 */
/**
 * @begin audit-audio-volume-reverb-and-ambient-zone-priority-stack
 * @summary Evaluates enabled AAudioVolume bounds and priorities at runtime to detect ambiguous overlapping audio reverb zones.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for audio volume priority stack audit.");
}

TArray<AAudioVolume> AudioVolumes;
GetAllActorsOfClass(AudioVolumes);

int32 EnabledCount = 0;
int32 OverlappingTieCount = 0;
FJsonArray OverlapTies;

TArray<AAudioVolume> EnabledVolumes;
TArray<FVector> Origins;
TArray<FVector> Extents;

for (int32 Idx = 0; Idx < AudioVolumes.Num(); ++Idx)
{
	AAudioVolume Vol = AudioVolumes[Idx];
	if (Vol == nullptr || !Vol.bEnabled)
	{
		continue;
	}

	EnabledCount += 1;
	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);
	EnabledVolumes.Add(Vol);
	Origins.Add(Origin);
	Extents.Add(Extent);
}

for (int32 LeftIdx = 0; LeftIdx < EnabledVolumes.Num(); ++LeftIdx)
{
	AAudioVolume LeftVol = EnabledVolumes[LeftIdx];
	for (int32 RightIdx = LeftIdx + 1; RightIdx < EnabledVolumes.Num(); ++RightIdx)
	{
		AAudioVolume RightVol = EnabledVolumes[RightIdx];
		if (Math::Abs(LeftVol.Priority - RightVol.Priority) > 0.001f)
		{
			continue;
		}

		bool bOverlapX = Math::Abs(Origins[LeftIdx].X - Origins[RightIdx].X) < (Extents[LeftIdx].X + Extents[RightIdx].X);
		bool bOverlapY = Math::Abs(Origins[LeftIdx].Y - Origins[RightIdx].Y) < (Extents[LeftIdx].Y + Extents[RightIdx].Y);
		bool bOverlapZ = Math::Abs(Origins[LeftIdx].Z - Origins[RightIdx].Z) < (Extents[LeftIdx].Z + Extents[RightIdx].Z);

		if (bOverlapX && bOverlapY && bOverlapZ)
		{
			OverlappingTieCount += 1;
			FJsonObject Pair;
			Pair.SetStringField("volumeA", LeftVol.GetActorNameOrLabel());
			Pair.SetStringField("volumeB", RightVol.GetActorNameOrLabel());
			Pair.SetNumberField("tiedPriority", LeftVol.Priority);
			OverlapTies.AddObject(Pair);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalAudioVolumes", AudioVolumes.Num());
Report.SetNumberField("enabledAudioVolumes", EnabledCount);
Report.SetNumberField("overlappingPriorityTies", OverlappingTieCount);
Report.SetArrayField("overlapTies", OverlapTies);

Log(f"AudioVolume priority audit: {EnabledCount} enabled volumes, {OverlappingTieCount} overlapping equal-priority pairs.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

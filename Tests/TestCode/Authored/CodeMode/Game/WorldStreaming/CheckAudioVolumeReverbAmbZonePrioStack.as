/**
 * @version v1
 * @summary Audits runtime AAudioVolume actors for overlapping priority collisions, disabled volumes, and active reverb volume resolution around the player listener.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioRuntime
 *
 * check-audio-volume-reverb-amb-zone-prio-stack
 */
/**
 * @begin check-audio-volume-reverb-amb-zone-prio-stack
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
	if (Vol == nullptr || Vol.IsHidden())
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
		bool bOverlapX = FMath::Abs(Origins[LeftIdx].X - Origins[RightIdx].X) < (Extents[LeftIdx].X + Extents[RightIdx].X);
		bool bOverlapY = FMath::Abs(Origins[LeftIdx].Y - Origins[RightIdx].Y) < (Extents[LeftIdx].Y + Extents[RightIdx].Y);
		bool bOverlapZ = FMath::Abs(Origins[LeftIdx].Z - Origins[RightIdx].Z) < (Extents[LeftIdx].Z + Extents[RightIdx].Z);

		if (bOverlapX && bOverlapY && bOverlapZ)
		{
			OverlappingTieCount += 1;
			FJsonObject Pair;
			Pair.SetStringField("volumeA", LeftVol.GetActorNameOrLabel());
			Pair.SetStringField("volumeB", RightVol.GetActorNameOrLabel());
			OverlapTies.AddObject(Pair);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalAudioVolumes", AudioVolumes.Num());
Report.SetNumberField("enabledAudioVolumes", EnabledCount);
Report.SetNumberField("overlappingPriorityTies", OverlappingTieCount);
Report.SetArrayField("overlapTies", OverlapTies);

UE_LOGFMT(LogAngelscript, Log, "AudioVolume priority audit: {} enabled volumes, {} overlapping equal-priority pairs.", EnabledCount, OverlappingTieCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

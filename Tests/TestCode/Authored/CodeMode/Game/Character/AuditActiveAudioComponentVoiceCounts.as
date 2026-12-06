/**
 * @version v1
 * @summary Audit active UAudioComponent voice counts across the runtime world, grouping playing sounds by asset path and flagging budget spikes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AudioRuntime
 *
 * audit-active-audio-component-voice-counts
 */
/**
 * @begin audit-active-audio-component-voice-counts
 * @summary Enumerates all UAudioComponents, counts playing and paused voices, aggregates per-sound counts, and flags excessive simultaneous instances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for active audio voice count audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

TMap<FString, int32> PlayingBySound;
int32 TotalComponents = 0;
int32 PlayingCount = 0;
int32 PausedCount = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Owner = Actors[ActorIdx];
	if (Owner == nullptr)
	{
		continue;
	}

	TArray<UAudioComponent> AudioComps;
	Owner.GetComponentsByClass(AudioComps);

	for (int32 CompIdx = 0; CompIdx < AudioComps.Num(); ++CompIdx)
	{
		UAudioComponent Audio = AudioComps[CompIdx];
		if (Audio == nullptr)
		{
			continue;
		}

		TotalComponents += 1;
		if (Audio.IsPlaying())
		{
			PlayingCount += 1;
			FString SoundKey = Audio.Sound != nullptr ? Audio.Sound.GetPathName() : "None";
			if (PlayingBySound.Contains(SoundKey))
			{
				PlayingBySound[SoundKey] = PlayingBySound[SoundKey] + 1;
			}
			else
			{
				PlayingBySound.Add(SoundKey, 1);
			}
		}

		if (Audio.bIsPaused)
		{
			PausedCount += 1;
		}
	}
}

FJsonArray HotSounds;
for (auto Key, auto Value : PlayingBySound)
{
	if (Value >= 4)
	{
		FJsonObject Hot;
		Hot.SetStringField("soundAsset", Key);
		Hot.SetNumberField("activeVoices", Value);
		HotSounds.AddObject(Hot);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalAudioComponents", TotalComponents);
Report.SetNumberField("playingVoices", PlayingCount);
Report.SetNumberField("pausedVoices", PausedCount);
Report.SetNumberField("uniquePlayingSounds", PlayingBySound.Num());
Report.SetNumberField("hotSoundCount", HotSounds.Num());
Report.SetArrayField("hotSounds", HotSounds);

Log(f"Audio voice audit: {PlayingCount} playing, {PausedCount} paused across {TotalComponents} UAudioComponents.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

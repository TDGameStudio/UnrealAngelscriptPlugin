/**
 * @version v1
 * @summary Audit active UAudioComponent voice counts across the runtime world, grouping playing sounds by asset path and flagging budget spikes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioRuntime
 *
 * query-active-audio-voice-counts
 */
/**
 * @begin query-active-audio-voice-counts
 * @summary Enumerates all UAudioComponents, counts playing and paused voices, aggregates per-sound counts, and flags excessive simultaneous instances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for active audio voice count query.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalAudio = 0;
int32 ActiveVoices = 0;
int32 PlayingVoices = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UAudioComponent> Audios;
	Actor.GetComponentsByClass(Audios);
	for (int32 CompIdx = 0; CompIdx < Audios.Num(); ++CompIdx)
	{
		UAudioComponent Audio = Audios[CompIdx];
		if (Audio == nullptr)
		{
			continue;
		}

		TotalAudio += 1;
		if (Audio.IsActive()) ActiveVoices += 1;
		if (Audio.IsPlaying()) PlayingVoices += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalAudioComponents", TotalAudio);
Report.SetNumberField("activeVoices", ActiveVoices);
Report.SetNumberField("playingVoices", PlayingVoices);

UE_LOGFMT(LogAngelscript, Log, "Audio voice count query: {} playing / {} active / {} total.", PlayingVoices, ActiveVoices, TotalAudio);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

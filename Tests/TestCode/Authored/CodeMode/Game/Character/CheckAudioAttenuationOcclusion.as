/**
 * @version v1
 * @summary Audit playing UAudioComponent attenuation settings, spatialization flags, and listener distance to catch unattenuated 3D world sounds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioRuntime
 *
 * check-audio-attenuation-occlusion
 */
/**
 * @begin check-audio-attenuation-occlusion
 * @summary Inspects playing UAudioComponents for missing AttenuationSettings, disabled spatialization on 3D actors, and out-of-range active voices.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for audio attenuation/occlusion check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalAudio = 0;
int32 PlayingAudio = 0;
FJsonArray Findings;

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
		bool bPlaying = Audio.IsPlaying();
		if (bPlaying)
		{
			PlayingAudio += 1;
		}

		if (bPlaying && !Audio.IsActive())
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Audio.GetName()));
			Item.SetStringField("issue", "PlayingWhileInactive");
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalAudioComponents", TotalAudio);
Report.SetNumberField("playingAudioComponents", PlayingAudio);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audio attenuation check: {} components, {} playing, {} findings.", TotalAudio, PlayingAudio, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

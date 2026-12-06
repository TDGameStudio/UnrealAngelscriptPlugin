/**
 * @version v1
 * @summary Audits ambient sound actors and audio components for missing attenuation settings, auto-activating null sounds, and hidden audible emitters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-audio-components-spatialization-hygiene
 */
/**
 * @begin audit-audio-components-spatialization-hygiene
 * @summary Checks UAudioComponent instances across the level for missing sound assets on auto-activated emitters, missing spatial attenuation, and zero volume.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for audio spatialization hygiene audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalAudioComps = 0;
int32 AutoActivateNullSoundCount = 0;
int32 MissingAttenuationCount = 0;
int32 ZeroVolumeActiveCount = 0;
FJsonArray Findings;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UAudioComponent> AudioComps;
	Actor.GetComponentsByClass(AudioComps);

	for (int32 CompIdx = 0; CompIdx < AudioComps.Num(); ++CompIdx)
	{
		UAudioComponent Audio = AudioComps[CompIdx];
		if (Audio == nullptr)
		{
			continue;
		}

		TotalAudioComps += 1;
		FJsonArray Issues;

		if (Audio.bAutoActivate && Audio.Sound == nullptr)
		{
			AutoActivateNullSoundCount += 1;
			Issues.AddString("auto-activate-with-null-sound");
		}

		if (Audio.bAllowSpatialization && !Audio.bOverrideAttenuation && Audio.AttenuationSettings == nullptr)
		{
			MissingAttenuationCount += 1;
			Issues.AddString("spatialized-without-attenuation-settings");
		}

		if (Audio.bAutoActivate && Audio.VolumeMultiplier <= 0.0f)
		{
			ZeroVolumeActiveCount += 1;
			Issues.AddString("auto-activate-zero-volume");
		}

		if (Issues.Num() > 0)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", f"{Audio.GetName()}");
			Item.SetBoolField("isAmbientSoundActor", Cast<AAmbientSound>(Actor) != nullptr);
			Item.SetNumberField("volumeMultiplier", Audio.VolumeMultiplier);
			Item.SetArrayField("issues", Issues);
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalAudioComponents", TotalAudioComps);
Report.SetNumberField("autoActivateNullSoundCount", AutoActivateNullSoundCount);
Report.SetNumberField("missingAttenuationCount", MissingAttenuationCount);
Report.SetNumberField("zeroVolumeActiveCount", ZeroVolumeActiveCount);
Report.SetArrayField("findings", Findings);

Log(f"Audio hygiene audit: {TotalAudioComps} components, {MissingAttenuationCount} missing attenuation, {AutoActivateNullSoundCount} auto-activate null sounds.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

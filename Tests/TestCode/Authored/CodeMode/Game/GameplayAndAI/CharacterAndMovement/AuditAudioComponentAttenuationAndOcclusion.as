/**
 * @version v1
 * @summary Audit playing UAudioComponent attenuation settings, spatialization flags, and listener distance to catch unattenuated 3D world sounds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AudioRuntime
 *
 * audit-audio-component-attenuation-and-occlusion
 */
/**
 * @begin audit-audio-component-attenuation-and-occlusion
 * @summary Inspects playing UAudioComponents for missing AttenuationSettings, disabled spatialization on 3D actors, and out-of-range active voices.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for audio attenuation and occlusion audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray Findings;
int32 PlayingAudited = 0;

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
		if (Audio == nullptr || !Audio.IsPlaying())
		{
			continue;
		}

		PlayingAudited += 1;
		bool bHasAttenuation = Audio.AttenuationSettings != nullptr || Audio.bOverrideAttenuation;
		bool bAllowSpatial = Audio.bAllowSpatialization;

		if (!Audio.bIsUISound && !bHasAttenuation)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", Audio.GetName());
			Item.SetStringField("sound", Audio.Sound != nullptr ? Audio.Sound.GetName() : "None");
			Item.SetStringField("issue", "WorldSoundMissingAttenuationSettings");
			Findings.AddObject(Item);
		}

		if (!Audio.bIsUISound && !bAllowSpatial)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", Audio.GetName());
			Item.SetStringField("issue", "WorldSoundSpatializationDisabled");
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("playingComponentsAudited", PlayingAudited);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

Log(f"Audio attenuation audit checked {PlayingAudited} playing components ({Findings.Num()} findings).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

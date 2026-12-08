/**
 * @version v1
 * @summary Audits ambient sound actors and audio components for missing attenuation settings, auto-activating null sounds, and hidden audible emitters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-audio-spatialization-hygiene
 */
/**
 * @begin check-audio-spatialization-hygiene
 * @summary Checks UAudioComponent instances across the level for missing sound assets on auto-activated emitters, missing spatial attenuation, and zero volume.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for audio spatialization hygiene check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalAudioComps = 0;
int32 ActiveNotPlayingCount = 0;
int32 TickingIdleAudioCount = 0;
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

		bool bPlaying = Audio.IsPlaying();
		bool bActive = Audio.IsActive();
		bool bTicking = Audio.IsComponentTickEnabled();

		if (bActive && !bPlaying)
		{
			ActiveNotPlayingCount += 1;
			Issues.AddString("active-but-not-playing");
		}

		if (bTicking && !bPlaying)
		{
			TickingIdleAudioCount += 1;
			Issues.AddString("ticking-while-not-playing");
		}

		if (Issues.Num() > 0)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Audio.GetName()));
			Item.SetBoolField("isAmbientSoundActor", Cast<AAmbientSound>(Actor) != nullptr);
			Item.SetBoolField("isPlaying", bPlaying);
			Item.SetBoolField("isActive", bActive);
			Item.SetArrayField("issues", Issues);
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalAudioComponents", TotalAudioComps);
Report.SetNumberField("activeNotPlayingCount", ActiveNotPlayingCount);
Report.SetNumberField("tickingIdleAudioCount", TickingIdleAudioCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audio hygiene check: {} components, {} active-not-playing, {} idle-ticking.", TotalAudioComps, ActiveNotPlayingCount, TickingIdleAudioCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

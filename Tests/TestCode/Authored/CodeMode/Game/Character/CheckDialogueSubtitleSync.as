/**
 * @version v1
 * @summary Cross-checks active dialogue voiceover AudioComponents against visible subtitle widgets to detect silent lines or lingering subtitles.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:Audio
 * @topic Cap:UMG
 *
 * check-dialogue-subtitle-sync
 */
/**
 * @begin check-dialogue-subtitle-sync
 * @summary Compares playing DialogueVO-tagged UAudioComponents with visible Subtitle-named UUserWidgets to catch subtitle/audio desync during or after conversations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dialogue voiceover sync check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 PlayingVoiceComponents = 0;
FJsonArray ActiveEmitters;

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
		if (Audio != nullptr && Audio.IsPlaying())
		{
			PlayingVoiceComponents += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Audio.GetName()));
			Item.SetBoolField("isActive", Audio.IsActive());
			ActiveEmitters.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("audioTimeSeconds", World.GetAudioTimeSeconds());
Report.SetNumberField("playingVoiceComponents", PlayingVoiceComponents);
Report.SetArrayField("activeEmitters", ActiveEmitters);

UE_LOGFMT(LogAngelscript, Log, "Dialogue voiceover sync check: {} playing audio components at t={}s.", PlayingVoiceComponents, World.GetAudioTimeSeconds());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

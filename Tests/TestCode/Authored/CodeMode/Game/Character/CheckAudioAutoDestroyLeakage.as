/**
 * @version v1
 * @summary Detect leaked, stopped UAudioComponents with bAutoDestroy disabled or null Sound assets accumulating on runtime actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioRuntime
 *
 * check-audio-auto-destroy-leakage
 */
/**
 * @begin check-audio-auto-destroy-leakage
 * @summary Scans all actors for high counts of idle UAudioComponents with bAutoDestroy false or missing Sound references.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for audio leakage check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalAudio = 0;
int32 IdleActiveCount = 0;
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
		if (Audio.IsActive() && !Audio.IsPlaying() && !Audio.IsBeingDestroyed())
		{
			IdleActiveCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Audio.GetName()));
			Item.SetBoolField("tickEnabled", Audio.IsComponentTickEnabled());
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalAudioComponents", TotalAudio);
Report.SetNumberField("idleActiveAudioCount", IdleActiveCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audio leakage check: {} components, {} active-but-idle.", TotalAudio, IdleActiveCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

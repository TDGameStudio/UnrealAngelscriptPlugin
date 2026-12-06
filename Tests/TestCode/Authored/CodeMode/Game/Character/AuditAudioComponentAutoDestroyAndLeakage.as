/**
 * @version v1
 * @summary Detect leaked, stopped UAudioComponents with bAutoDestroy disabled or null Sound assets accumulating on runtime actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AudioRuntime
 *
 * audit-audio-component-auto-destroy-and-leakage
 */
/**
 * @begin audit-audio-component-auto-destroy-and-leakage
 * @summary Scans all actors for high counts of idle UAudioComponents with bAutoDestroy false or missing Sound references.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for audio component leakage audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray SuspectedLeaks;
int32 IdleNoAutoDestroyTotal = 0;
int32 NullSoundTotal = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Owner = Actors[ActorIdx];
	if (Owner == nullptr)
	{
		continue;
	}

	TArray<UAudioComponent> AudioComps;
	Owner.GetComponentsByClass(AudioComps);
	if (AudioComps.Num() == 0)
	{
		continue;
	}

	int32 IdleNoAuto = 0;
	int32 NullSounds = 0;

	for (int32 CompIdx = 0; CompIdx < AudioComps.Num(); ++CompIdx)
	{
		UAudioComponent Audio = AudioComps[CompIdx];
		if (Audio == nullptr)
		{
			continue;
		}

		if (Audio.Sound == nullptr)
		{
			NullSounds += 1;
			NullSoundTotal += 1;
		}

		if (!Audio.IsPlaying() && !Audio.bAutoDestroy)
		{
			IdleNoAuto += 1;
			IdleNoAutoDestroyTotal += 1;
		}
	}

	if (IdleNoAuto >= 6 || NullSounds >= 3)
	{
		FJsonObject Leak;
		Leak.SetStringField("actor", Owner.GetActorNameOrLabel());
		Leak.SetNumberField("totalAudioComponents", AudioComps.Num());
		Leak.SetNumberField("idleNoAutoDestroyCount", IdleNoAuto);
		Leak.SetNumberField("nullSoundCount", NullSounds);
		SuspectedLeaks.AddObject(Leak);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("idleNoAutoDestroyTotal", IdleNoAutoDestroyTotal);
Report.SetNumberField("nullSoundTotal", NullSoundTotal);
Report.SetNumberField("suspectedLeakActorCount", SuspectedLeaks.Num());
Report.SetArrayField("suspectedLeaks", SuspectedLeaks);

Log(f"Audio component leak audit found {SuspectedLeaks.Num()} actors with accumulated idle/null UAudioComponents.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

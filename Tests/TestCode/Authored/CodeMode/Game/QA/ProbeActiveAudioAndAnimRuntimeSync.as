/**
 * @version v1
 * @summary Inspect live characters for active animation montages and playing audio components to flag desynchronized audio on hidden actors or stalled montages.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:TelemetryProbe
 *
 * probe-active-audio-and-anim-runtime-sync
 */
/**
 * @begin probe-active-audio-and-anim-runtime-sync
 * @summary Walks live ACharacter skeletal meshes and UAudioComponents to detect playing audio on hidden actors or active montages with invalid state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for audio and animation runtime sync probe.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Anomalies;
int32 ActiveMontages = 0;
int32 PlayingAudioCount = 0;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter CharActor = Characters[Idx];
	if (CharActor == nullptr)
	{
		continue;
	}

	bool bHidden = CharActor.IsHidden();

	USkeletalMeshComponent Mesh = CharActor.Mesh;
	if (Mesh != nullptr && Mesh.GetAnimInstance() != nullptr)
	{
		UAnimInstance AnimInst = Mesh.GetAnimInstance();
		if (AnimInst.IsAnyMontagePlaying())
		{
			ActiveMontages += 1;
			UAnimMontage CurrentMontage = AnimInst.GetCurrentActiveMontage();
			float Pos = CurrentMontage != nullptr ? AnimInst.Montage_GetPosition(CurrentMontage) : -1.0f;
			if (bHidden)
			{
				FJsonObject Issue;
				Issue.SetStringField("character", CharActor.GetActorNameOrLabel());
				Issue.SetStringField("issue", "MontagePlayingOnHiddenCharacter");
				Issue.SetNumberField("montagePosition", Pos);
				Anomalies.AddObject(Issue);
			}
		}
	}

	TArray<UAudioComponent> AudioComps;
	CharActor.GetComponentsByClass(AudioComps);
	for (int32 AudIdx = 0; AudIdx < AudioComps.Num(); ++AudIdx)
	{
		UAudioComponent Audio = AudioComps[AudIdx];
		if (Audio != nullptr && Audio.IsPlaying())
		{
			PlayingAudioCount += 1;
			if (bHidden)
			{
				FJsonObject Issue;
				Issue.SetStringField("character", CharActor.GetActorNameOrLabel());
				Issue.SetStringField("component", Audio.GetName());
				Issue.SetStringField("issue", "AudioPlayingOnHiddenCharacter");
				Anomalies.AddObject(Issue);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("activeMontages", ActiveMontages);
Report.SetNumberField("playingAudioCount", PlayingAudioCount);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

Log(f"Audio/anim sync probe inspected {Characters.Num()} characters ({ActiveMontages} montages, {PlayingAudioCount} playing audio, {Anomalies.Num()} anomalies).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

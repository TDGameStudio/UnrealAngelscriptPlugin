/**
 * @version v1
 * @summary Audit UAudioComponent low-pass filter, high-pass filter, volume, and pitch multiplier anomalies on live world audio components.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AudioRuntime
 *
 * audit-audio-component-filter-lpf-hpf-anomalies
 */
/**
 * @begin audit-audio-component-filter-lpf-hpf-anomalies
 * @summary Detects inverted HPF/LPF frequency cutoffs, muted playing voices with zero volume multiplier, and extreme pitch shifts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for audio filter LPF/HPF audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray Anomalies;
int32 AuditedComponents = 0;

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

		AuditedComponents += 1;
		bool bLpf = Audio.bEnableLowPassFilter;
		bool bHpf = Audio.bEnableHighPassFilter;
		float64 LpfFreq = Audio.LowPassFilterFrequency;
		float64 HpfFreq = Audio.HighPassFilterFrequency;
		float64 Vol = Audio.VolumeMultiplier;
		float64 Pitch = Audio.PitchMultiplier;

		if (bLpf && bHpf && HpfFreq >= LpfFreq)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", Audio.GetName());
			Item.SetNumberField("hpfFrequencyHz", HpfFreq);
			Item.SetNumberField("lpfFrequencyHz", LpfFreq);
			Item.SetStringField("issue", "InvertedHighPassAndLowPassFilterCutoffs");
			Anomalies.AddObject(Item);
		}

		if (Audio.IsPlaying() && Vol <= 0.001)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", Audio.GetName());
			Item.SetNumberField("volumeMultiplier", Vol);
			Item.SetStringField("issue", "PlayingAudioComponentWithZeroVolume");
			Anomalies.AddObject(Item);
		}

		if (Pitch < 0.1 || Pitch > 4.0)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Owner.GetActorNameOrLabel());
			Item.SetStringField("component", Audio.GetName());
			Item.SetNumberField("pitchMultiplier", Pitch);
			Item.SetStringField("issue", "ExtremePitchMultiplier");
			Anomalies.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedComponents", AuditedComponents);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

Log(f"Audio filter and gain audit checked {AuditedComponents} components ({Anomalies.Num()} anomalies).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

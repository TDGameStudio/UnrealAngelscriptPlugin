/**
 * @version v1
 * @summary Detects SoundCues with excessive gain multipliers that risk digital clipping or muted zero-volume outputs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * detect-sound-cue-hardcoded-volume-overdrive
 */
/**
 * @begin detect-sound-cue-hardcoded-volume-overdrive
 * @summary Inspects SoundCue VolumeMultiplier, Modulator VolumeMax, and Mixer InputVolume arrays for clipping or silent gain staging.
 * @topic CodeMode
 */
float MaxSafeGain = 1.5;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray GainHazards;
int32 ScannedCues = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundCue Cue = Cast<USoundCue>(Assets[Index].GetAsset());
	if (Cue == nullptr)
	{
		continue;
	}

	ScannedCues += 1;
	float PeakModulatorVolume = 1.0;
	float PeakMixerVolume = 1.0;
	bool bHasMutedInput = false;

	for (int32 NodeIdx = 0; NodeIdx < Cue.AllNodes.Num(); ++NodeIdx)
	{
		USoundNodeModulator Modulator = Cast<USoundNodeModulator>(Cue.AllNodes[NodeIdx]);
		if (Modulator != nullptr)
		{
			PeakModulatorVolume = FMath::Max(PeakModulatorVolume, Modulator.VolumeMax);
			if (Modulator.VolumeMax <= 0.001)
			{
				bHasMutedInput = true;
			}
			continue;
		}

		USoundNodeMixer Mixer = Cast<USoundNodeMixer>(Cue.AllNodes[NodeIdx]);
		if (Mixer != nullptr)
		{
			for (int32 InIdx = 0; InIdx < Mixer.InputVolume.Num(); ++InIdx)
			{
				PeakMixerVolume = FMath::Max(PeakMixerVolume, Mixer.InputVolume[InIdx]);
				if (Mixer.InputVolume[InIdx] <= 0.001)
				{
					bHasMutedInput = true;
				}
			}
		}
	}

	float EstimatedPeakGain = Cue.VolumeMultiplier * PeakModulatorVolume * PeakMixerVolume;
	bool bOverdriven = EstimatedPeakGain > MaxSafeGain;
	bool bSilentCue = Cue.VolumeMultiplier <= 0.001;

	if (bOverdriven || bSilentCue || bHasMutedInput)
	{
		FJsonObject Entry;
		Entry.SetStringField("soundCue", Cue.GetPathName());
		Entry.SetNumberField("rootVolumeMultiplier", Cue.VolumeMultiplier);
		Entry.SetNumberField("estimatedPeakGain", EstimatedPeakGain);
		Entry.SetBoolField("overdriven", bOverdriven);
		Entry.SetBoolField("silentRoot", bSilentCue);
		Entry.SetBoolField("hasMutedNodeInput", bHasMutedInput);
		GainHazards.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSoundCues", ScannedCues);
Report.SetNumberField("maxSafeGain", MaxSafeGain);
Report.SetNumberField("hazardCount", GainHazards.Num());
Report.SetArrayField("gainHazards", GainHazards);

UE_LOGFMT(LogAngelscript, Log, "Audited gain staging on {} SoundCues; flagged {} clipping or muted hazards.", ScannedCues, GainHazards.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

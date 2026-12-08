/**
 * @version v1
 * @summary Clamps extreme pitch variation bounds on SoundNodeModulator nodes across SFX SoundCues to prevent resampling artifacts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * batch-normalize-sound-cue-subtitles-and-pitch-limits
 */
/**
 * @begin batch-normalize-sound-cue-subtitles-and-pitch-limits
 * @summary Clamps USoundNodeModulator PitchMin and PitchMax to [0.5, 2.0] and fixes inverted pitch ranges on /Game/Audio/SFX SoundCues.
 * @topic CodeMode
 */
float SafePitchFloor = 0.5;
float SafePitchCeiling = 2.0;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio/SFX"), Assets, true);

FJsonArray ModifiedCues;
int32 ScannedCues = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundCue Cue = Cast<USoundCue>(Assets[Index].GetAsset());
	if (Cue == nullptr)
	{
		continue;
	}

	ScannedCues += 1;
	int32 FixedNodes = 0;

	for (int32 NodeIdx = 0; NodeIdx < Cue.AllNodes.Num(); ++NodeIdx)
	{
		USoundNodeModulator Modulator = Cast<USoundNodeModulator>(Cue.AllNodes[NodeIdx]);
		if (Modulator == nullptr)
		{
			continue;
		}

		float OrigMin = Modulator.PitchMin;
		float OrigMax = Modulator.PitchMax;
		float ClampedMin = FMath::Clamp(OrigMin, SafePitchFloor, SafePitchCeiling);
		float ClampedMax = FMath::Clamp(OrigMax, SafePitchFloor, SafePitchCeiling);

		if (ClampedMin > ClampedMax)
		{
			float SwapVal = ClampedMin;
			ClampedMin = ClampedMax;
			ClampedMax = SwapVal;
		}

		if (!FMath::IsNearlyEqual(OrigMin, ClampedMin) || !FMath::IsNearlyEqual(OrigMax, ClampedMax))
		{
			Modulator.Modify();
			Modulator.PitchMin = ClampedMin;
			Modulator.PitchMax = ClampedMax;
			FixedNodes += 1;
		}
	}

	if (FixedNodes > 0)
	{
		Cue.Modify();
		Cue.PostEditChange();

		FJsonObject Entry;
		Entry.SetStringField("soundCue", Cue.GetPathName());
		Entry.SetNumberField("clampedModulatorNodes", FixedNodes);
		ModifiedCues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSoundCues", ScannedCues);
Report.SetNumberField("modifiedCueCount", ModifiedCues.Num());
Report.SetArrayField("modifiedCues", ModifiedCues);

UE_LOGFMT(LogAngelscript, Log, "Normalized pitch bounds on {} of {} SFX SoundCues.", ModifiedCues.Num(), ScannedCues);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

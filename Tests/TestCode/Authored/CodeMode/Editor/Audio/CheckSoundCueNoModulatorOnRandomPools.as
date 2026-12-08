/**
 * @version v1
 * @summary Audits SoundCues with Random variation pools that lack a Modulator node for pitch and volume anti-repetition.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * check-sound-cue-no-modulator-on-random-pools
 */
/**
 * @begin check-sound-cue-no-modulator-on-random-pools
 * @summary Flags SFX SoundCues containing USoundNodeRandom without a USoundNodeModulator to prevent robotic machine-gunning.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio/SFX"), Assets, true);

FJsonArray UnmodulatedCues;
int32 RandomPoolCueCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundCue Cue = Cast<USoundCue>(Assets[Index].GetAsset());
	if (Cue == nullptr)
	{
		continue;
	}

	bool bHasRandom = false;
	bool bHasModulator = false;
	int32 WaveVariationCount = 0;

	for (int32 NodeIdx = 0; NodeIdx < Cue.AllNodes.Num(); ++NodeIdx)
	{
		USoundNode Node = Cue.AllNodes[NodeIdx];
		if (Node == nullptr)
		{
			continue;
		}
		if (Cast<USoundNodeRandom>(Node) != nullptr)
		{
			bHasRandom = true;
		}
		else if (Cast<USoundNodeModulator>(Node) != nullptr)
		{
			bHasModulator = true;
		}
		else if (Cast<USoundNodeWavePlayer>(Node) != nullptr)
		{
			WaveVariationCount += 1;
		}
	}

	if (!bHasRandom)
	{
		continue;
	}

	RandomPoolCueCount += 1;
	if (!bHasModulator)
	{
		FJsonObject Entry;
		Entry.SetStringField("soundCue", Cue.GetPathName());
		Entry.SetNumberField("waveVariationCount", WaveVariationCount);
		Entry.SetNumberField("totalNodes", Cue.AllNodes.Num());
		UnmodulatedCues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("randomPoolCues", RandomPoolCueCount);
Report.SetNumberField("missingModulatorCount", UnmodulatedCues.Num());
Report.SetArrayField("unmodulatedCues", UnmodulatedCues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} randomized SFX SoundCues; {} lack a USoundNodeModulator.", RandomPoolCueCount, UnmodulatedCues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

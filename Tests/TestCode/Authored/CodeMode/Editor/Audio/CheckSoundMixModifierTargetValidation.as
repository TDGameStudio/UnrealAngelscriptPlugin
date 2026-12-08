/**
 * @version v1
 * @summary Validates USoundMix modifier entries for null SoundClass targets, duplicate class rules, and extreme volume or pitch values.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-sound-mix-modifier-target-validation
 */
/**
 * @begin check-sound-mix-modifier-target-validation
 * @summary Inspects SoundClassEffects arrays across all USoundMix assets under /Game/Audio for invalid adjusters or duplicate targets.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray MixIssues;
int32 ScannedMixes = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundMix SoundMix = Cast<USoundMix>(Assets[Index].GetAsset());
	if (SoundMix == nullptr)
	{
		continue;
	}

	ScannedMixes += 1;
	TSet<USoundClass> SeenClasses;

	for (int32 FxIdx = 0; FxIdx < SoundMix.SoundClassEffects.Num(); ++FxIdx)
	{
		FSoundClassAdjuster Adj = SoundMix.SoundClassEffects[FxIdx];
		bool bNullTarget = Adj.SoundClassObject == nullptr;
		bool bDuplicateTarget = !bNullTarget && SeenClasses.Contains(Adj.SoundClassObject);
		bool bExtremeVolume = Adj.VolumeAdjuster < 0.0 || Adj.VolumeAdjuster > 2.0;
		bool bExtremePitch = Adj.PitchAdjuster < 0.25 || Adj.PitchAdjuster > 4.0;

		if (!bNullTarget)
		{
			SeenClasses.Add(Adj.SoundClassObject);
		}

		if (bNullTarget || bDuplicateTarget || bExtremeVolume || bExtremePitch)
		{
			FJsonObject Entry;
			Entry.SetStringField("soundMix", SoundMix.GetPathName());
			Entry.SetNumberField("modifierIndex", FxIdx);
			Entry.SetStringField("targetClass", bNullTarget ? "Null" : Adj.SoundClassObject.GetName());
			Entry.SetNumberField("volumeAdjuster", Adj.VolumeAdjuster);
			Entry.SetNumberField("pitchAdjuster", Adj.PitchAdjuster);
			Entry.SetBoolField("nullTarget", bNullTarget);
			Entry.SetBoolField("duplicateTarget", bDuplicateTarget);
			Entry.SetBoolField("extremeAdjuster", bExtremeVolume || bExtremePitch);
			MixIssues.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSoundMixes", ScannedMixes);
Report.SetNumberField("issueCount", MixIssues.Num());
Report.SetArrayField("issues", MixIssues);

UE_LOGFMT(LogAngelscript, Log, "Validated {} USoundMix assets; found {} modifier target or adjuster defects.", ScannedMixes, MixIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

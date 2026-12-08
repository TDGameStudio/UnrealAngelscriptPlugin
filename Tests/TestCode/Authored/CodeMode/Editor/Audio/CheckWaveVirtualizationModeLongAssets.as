/**
 * @version v1
 * @summary Audits SoundWave virtualization mode so looping music and ambiences stay synchronized while short SFX avoid virtual voice leaks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-wave-virtualization-mode-long-assets
 */
/**
 * @begin check-wave-virtualization-mode-long-assets
 * @summary Checks EVirtualizationMode across SoundWaves to ensure Music and long loops use PlayWhenSilent while short one-shots disable virtualization.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray Mismatches;
int32 ScannedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundWave Wave = Cast<USoundWave>(Assets[Index].GetAsset());
	if (Wave == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	FString Path = Wave.GetPathName();
	bool bIsMusicOrLongLoop = Path.Contains("/Music/") || (Wave.bLooping && Wave.Duration >= 10.0);
	bool bIsShortOneShot = !Wave.bLooping && Wave.Duration > 0.0 && Wave.Duration <= 2.0;

	if (bIsMusicOrLongLoop && Wave.VirtualizationMode != EVirtualizationMode::PlayWhenSilent)
	{
		FJsonObject Entry;
		Entry.SetStringField("asset", Path);
		Entry.SetStringField("currentMode", FString::Format("{}", Wave.VirtualizationMode));
		Entry.SetStringField("expectedMode", "PlayWhenSilent");
		Entry.SetStringField("reason", "Music and long loops should remain time-synced when culled.");
		Mismatches.AddObject(Entry);
	}
	else if (bIsShortOneShot && Wave.VirtualizationMode == EVirtualizationMode::PlayWhenSilent)
	{
		FJsonObject Entry;
		Entry.SetStringField("asset", Path);
		Entry.SetStringField("currentMode", FString::Format("{}", Wave.VirtualizationMode));
		Entry.SetStringField("expectedMode", "Disabled");
		Entry.SetStringField("reason", "Short one-shot SFX should not occupy virtual voice slots.");
		Mismatches.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSoundWaves", ScannedCount);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "Audited virtualization modes across {} SoundWaves; found {} policy mismatches.", ScannedCount, Mismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

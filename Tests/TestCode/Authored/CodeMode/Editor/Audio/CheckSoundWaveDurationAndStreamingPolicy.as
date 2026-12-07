/**
 * @version v1
 * @summary Audits SoundWave duration against LoadingBehavior to prevent memory bloat on long tracks and latency spikes on short cues.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-sound-wave-duration-and-streaming-policy
 */
/**
 * @begin check-sound-wave-duration-and-streaming-policy
 * @summary Flags long SoundWaves retained in memory and ultra-short SoundWaves configured as LoadOnDemand.
 * @topic CodeMode
 */
float LongWaveThresholdSeconds = 8.0;
float ShortUiWaveThresholdSeconds = 0.5;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/Audio", Assets, true);

FJsonArray PolicyViolations;
int32 ScannedCount = 0;
int32 LongRetainedCount = 0;
int32 ShortOnDemandCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundWave Wave = Cast<USoundWave>(Assets[Index].GetAsset());
	if (Wave == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	float Duration = Wave.Duration;
	ESoundWaveLoadingBehavior Behavior = Wave.LoadingBehavior;

	bool bLongRetained = Duration >= LongWaveThresholdSeconds
		&& (Behavior == ESoundWaveLoadingBehavior::RetainOnLoad || Behavior == ESoundWaveLoadingBehavior::ForceInline);
	bool bShortOnDemand = Duration > 0.0 && Duration <= ShortUiWaveThresholdSeconds
		&& Behavior == ESoundWaveLoadingBehavior::LoadOnDemand;

	if (!bLongRetained && !bShortOnDemand)
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("asset", Wave.GetPathName());
	Entry.SetNumberField("durationSeconds", Duration);
	Entry.SetStringField("loadingBehavior", f"{Behavior}");

	if (bLongRetained)
	{
		LongRetainedCount += 1;
		Entry.SetStringField("issue", "LongSoundWaveRetainedInMemory");
		Entry.SetStringField("recommendedBehavior", "PrimeOnLoad or LoadOnDemand");
	}
	else
	{
		ShortOnDemandCount += 1;
		Entry.SetStringField("issue", "ShortTransientUsesLoadOnDemand");
		Entry.SetStringField("recommendedBehavior", "PrimeOnLoad or RetainOnLoad");
	}

	PolicyViolations.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedSoundWaves", ScannedCount);
Report.SetNumberField("longRetainedViolations", LongRetainedCount);
Report.SetNumberField("shortOnDemandViolations", ShortOnDemandCount);
Report.SetArrayField("violations", PolicyViolations);

Log(f"Audited {ScannedCount} SoundWaves for streaming policy: {LongRetainedCount} long-retained, {ShortOnDemandCount} short-on-demand.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

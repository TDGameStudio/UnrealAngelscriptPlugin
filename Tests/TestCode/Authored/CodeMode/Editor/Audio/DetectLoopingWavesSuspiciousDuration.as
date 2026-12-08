/**
 * @version v1
 * @summary Detects looping SoundWaves with click-prone short durations, unstreamed long durations, or non-conforming naming.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * detect-looping-sound-waves-with-suspicious-duration
 */
/**
 * @begin detect-looping-sound-waves-with-suspicious-duration
 * @summary Audits SoundWaves flagged bLooping for sub-250ms buzz hazards, long retained loops, and missing _Loop suffixes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray Findings;
int32 LoopingCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundWave Wave = Cast<USoundWave>(Assets[Index].GetAsset());
	if (Wave == nullptr || !Wave.bLooping)
	{
		continue;
	}

	LoopingCount += 1;
	FString AssetName = Wave.GetName();
	float Duration = Wave.Duration;
	bool bTooShort = Duration > 0.0 && Duration < 0.25;
	bool bLongUnstreamed = Duration > 30.0
		&& Wave.LoadingBehavior == ESoundWaveLoadingBehavior::RetainOnLoad;
	bool bMissingLoopSuffix = !AssetName.EndsWith("_Loop") && !AssetName.Contains("_Loop_");

	if (!bTooShort && !bLongUnstreamed && !bMissingLoopSuffix)
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("asset", Wave.GetPathName());
	Entry.SetNumberField("durationSeconds", Duration);
	Entry.SetBoolField("tooShortForSeamlessLoop", bTooShort);
	Entry.SetBoolField("longLoopRetainedInMemory", bLongUnstreamed);
	Entry.SetBoolField("missingLoopNamingConvention", bMissingLoopSuffix);
	Findings.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalLoopingWaves", LoopingCount);
Report.SetNumberField("suspiciousLoopCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} looping SoundWaves; flagged {} with duration, streaming, or naming issues.", LoopingCount, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

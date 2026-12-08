/**
 * @version v1
 * @summary Audits SoundWave assets under /Game/Audio for non-standard sample rates that violate platform audio budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-sound-wave-sample-rate-compliance
 */
/**
 * @begin check-sound-wave-sample-rate-compliance
 * @summary Checks SoundWave platform sample rates against category limits for Music, Dialogue, and SFX assets.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray Violations;
TMap<int32, int32> SampleRateHistogram;
int32 ScannedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundWave Wave = Cast<USoundWave>(Assets[Index].GetAsset());
	if (Wave == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	FString AssetPath = Wave.GetPathName();
	int32 SampleRate = FMath::RoundToInt(Wave.GetSampleRateForCurrentPlatform());

	int32 ExistingCount = 0;
	if (SampleRateHistogram.Find(SampleRate, ExistingCount))
	{
		SampleRateHistogram[SampleRate] = ExistingCount + 1;
	}
	else
	{
		SampleRateHistogram.Add(SampleRate, 1);
	}

	bool bIsMusicOrDialogue = AssetPath.Contains("/Music/") || AssetPath.Contains("/Dialogue/");
	bool bValid = false;
	FString Reason = "";

	if (bIsMusicOrDialogue)
	{
		bValid = (SampleRate == 48000 || SampleRate == 44100);
		if (!bValid)
		{
			Reason = "Music and Dialogue waves must use 44100 Hz or 48000 Hz.";
		}
	}
	else
	{
		bValid = (SampleRate == 48000 || SampleRate == 44100 || SampleRate == 32000 || SampleRate == 24000);
		if (!bValid)
		{
			Reason = SampleRate > 48000
				? "Sample rate exceeds 48000 Hz studio ceiling and wastes memory."
				: "Sample rate is non-standard or below minimum quality floor.";
		}
	}

	if (!bValid)
	{
		FJsonObject Entry;
		Entry.SetStringField("asset", AssetPath);
		Entry.SetNumberField("sampleRate", SampleRate);
		Entry.SetBoolField("musicOrDialogue", bIsMusicOrDialogue);
		Entry.SetStringField("reason", Reason);
		Violations.AddObject(Entry);
	}
}

FJsonObject HistogramJson;
for (auto& __Pair : SampleRateHistogram)
{
	auto Rate = __Pair.Key;
	auto Count = __Pair.Value;
	HistogramJson.SetNumberField(FString::Format("{}", Rate), Count);
}

FJsonObject Report;
Report.SetNumberField("scannedSoundWaves", ScannedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetObjectField("sampleRateHistogram", HistogramJson);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} SoundWave assets for sample rate compliance; found {} violations.", ScannedCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

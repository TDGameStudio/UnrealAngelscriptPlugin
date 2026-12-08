/**
 * @version v1
 * @summary Audits USoundConcurrency presets for excessive MaxCount voice limits and unsafe resolution rules.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-sound-concurrency-limits-and-res-rules
 */
/**
 * @begin check-sound-concurrency-limits-and-res-rules
 * @summary Inspects USoundConcurrency assets under /Game/Audio for MaxCount above 16, PreventNew on critical pools, or zero retrigger throttle.
 * @topic CodeMode
 */
int32 MaxAllowedVoicePool = 16;
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray FlaggedPresets;
int32 ScannedPresets = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundConcurrency Preset = Cast<USoundConcurrency>(Assets[Index].GetAsset());
	if (Preset == nullptr)
	{
		continue;
	}

	ScannedPresets += 1;
	FSoundConcurrencySettings Settings = Preset.Concurrency;
	FString AssetName = Preset.GetName();
	bool bTooManyVoices = Settings.MaxCount > MaxAllowedVoicePool;
	bool bCriticalPreventNew = (AssetName.Contains("Dialogue") || AssetName.Contains("UI"))
		&& Settings.ResolutionRule == EMaxConcurrentResolutionRule::PreventNew;
	bool bRapidNoRetrigger = (AssetName.Contains("Weapon") || AssetName.Contains("Impact") || AssetName.Contains("Footstep"))
		&& Settings.RetriggerTime <= 0.0;

	if (bTooManyVoices || bCriticalPreventNew || bRapidNoRetrigger)
	{
		FJsonObject Entry;
		Entry.SetStringField("preset", Preset.GetPathName());
		Entry.SetNumberField("maxCount", Settings.MaxCount);
		Entry.SetStringField("resolutionRule", FString::Format("{}", Settings.ResolutionRule));
		Entry.SetNumberField("retriggerTime", Settings.RetriggerTime);
		Entry.SetBoolField("exceedsVoiceCap", bTooManyVoices);
		Entry.SetBoolField("unsafePreventNewOnCritical", bCriticalPreventNew);
		Entry.SetBoolField("missingRetriggerThrottle", bRapidNoRetrigger);
		FlaggedPresets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedConcurrencyPresets", ScannedPresets);
Report.SetNumberField("flaggedPresetCount", FlaggedPresets.Num());
Report.SetArrayField("flaggedPresets", FlaggedPresets);

UE_LOGFMT(LogAngelscript, Log, "Audited {} USoundConcurrency presets; flagged {} misconfigured voice limits.", ScannedPresets, FlaggedPresets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

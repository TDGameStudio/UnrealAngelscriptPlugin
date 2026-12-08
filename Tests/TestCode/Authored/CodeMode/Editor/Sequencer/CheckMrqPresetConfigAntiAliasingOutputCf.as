/**
 * @version v1
 * @summary Audits Movie Render Queue primary config presets for anti-aliasing sample budgets, output settings, and render passes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-mrq-preset-config-anti-aliasing-output-cf
 */
/**
 * @begin check-mrq-preset-config-anti-aliasing-output-cf
 * @summary Validates UMoviePipelinePrimaryConfig assets under /Game/Cinematics/MRQPresets for sample ceilings, frame padding, and deferred passes.
 * @topic CodeMode
 */
int32 MaxCombinedSamples = 64;
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics/MRQPresets"), Assets, true);

FJsonArray PresetFindings;
int32 ScannedPresets = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMoviePipelinePrimaryConfig Config = Cast<UMoviePipelinePrimaryConfig>(Assets[Index].GetAsset());
	if (Config == nullptr)
	{
		continue;
	}

	ScannedPresets += 1;
	UMoviePipelineAntiAliasingSetting AaSetting = Cast<UMoviePipelineAntiAliasingSetting>(
		Config.FindSettingByClass(UMoviePipelineAntiAliasingSetting::StaticClass()));
	UMoviePipelineOutputSetting OutputSetting = Cast<UMoviePipelineOutputSetting>(
		Config.FindSettingByClass(UMoviePipelineOutputSetting::StaticClass()));
	UMoviePipelineDeferredPassBase DeferredPass = Cast<UMoviePipelineDeferredPassBase>(
		Config.FindSettingByClass(UMoviePipelineDeferredPassBase::StaticClass()));

	int32 CombinedSamples = AaSetting != nullptr
		? AaSetting.SpatialSampleCount * AaSetting.TemporalSampleCount
		: 1;
	bool bSamplesTooHigh = CombinedSamples > MaxCombinedSamples;
	bool bMissingDeferredPass = DeferredPass == nullptr;
	bool bInsufficientPadding = OutputSetting != nullptr && OutputSetting.ZeroPadFrameNumbers < 4;
	bool bMissingOutputSetting = OutputSetting == nullptr;

	if (bSamplesTooHigh || bMissingDeferredPass || bInsufficientPadding || bMissingOutputSetting)
	{
		FJsonObject Entry;
		Entry.SetStringField("preset", Config.GetPathName());
		Entry.SetNumberField("combinedAaSamples", CombinedSamples);
		Entry.SetBoolField("exceedsSampleBudget", bSamplesTooHigh);
		Entry.SetBoolField("missingDeferredPass", bMissingDeferredPass);
		Entry.SetBoolField("missingOutputSetting", bMissingOutputSetting);
		Entry.SetBoolField("insufficientZeroPadFrames", bInsufficientPadding);
		PresetFindings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPresets", ScannedPresets);
Report.SetNumberField("maxCombinedSamples", MaxCombinedSamples);
Report.SetNumberField("flaggedPresetCount", PresetFindings.Num());
Report.SetArrayField("findings", PresetFindings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} MRQ presets; flagged {} with anti-aliasing, pass, or output defects.", ScannedPresets, PresetFindings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

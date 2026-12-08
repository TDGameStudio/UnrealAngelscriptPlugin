/**
 * @version v1
 * @summary Audits PostProcessVolume exposure and bloom override settings to detect conflicting metering modes or blown-out bloom.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-post-process-exposure-bloom-overrides
 */
/**
 * @begin check-post-process-exposure-bloom-overrides
 * @summary Inspects PostProcessVolume Settings text via FPropertyBridge for auto-exposure and bloom override flags.
 * @topic CodeMode
 */
TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

int32 ExposureOverrideCount = 0;
int32 BloomOverrideCount = 0;
FJsonArray VolumeSummaries;

for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	APostProcessVolume Vol = Volumes[Index];
	if (Vol == nullptr || !Vol.bEnabled)
	{
		continue;
	}

	FString SettingsText = CodeMode::Reflection::GetPropertyText(Vol, "Settings");
	bool bOverridesExposure = SettingsText.Contains("bOverride_AutoExposureBias=True") || SettingsText.Contains("bOverride_AutoExposureMethod=True");
	bool bOverridesExposureRange = SettingsText.Contains("bOverride_AutoExposureMinBrightness=True") || SettingsText.Contains("bOverride_AutoExposureMaxBrightness=True");
	bool bOverridesBloom = SettingsText.Contains("bOverride_BloomIntensity=True") || SettingsText.Contains("bOverride_BloomThreshold=True");

	if (bOverridesExposure || bOverridesExposureRange)
	{
		ExposureOverrideCount += 1;
	}
	if (bOverridesBloom)
	{
		BloomOverrideCount += 1;
	}

	if (bOverridesExposure || bOverridesExposureRange || bOverridesBloom)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Vol.GetActorNameOrLabel());
		Item.SetNumberField("priority", Vol.Priority);
		Item.SetBoolField("unbound", Vol.bUnbound);
		Item.SetBoolField("overridesExposure", bOverridesExposure);
		Item.SetBoolField("overridesExposureRange", bOverridesExposureRange);
		Item.SetBoolField("overridesBloom", bOverridesBloom);
		VolumeSummaries.AddObject(Item);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} PostProcessVolumes: {} override exposure, {} override bloom.", Volumes.Num(), ExposureOverrideCount, BloomOverrideCount);

FJsonObject Report;
Report.SetNumberField("totalVolumes", Volumes.Num());
Report.SetNumberField("exposureOverrideCount", ExposureOverrideCount);
Report.SetNumberField("bloomOverrideCount", BloomOverrideCount);
Report.SetArrayField("overridingVolumes", VolumeSummaries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

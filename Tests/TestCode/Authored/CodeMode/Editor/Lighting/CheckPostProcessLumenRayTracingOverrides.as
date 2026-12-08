/**
 * @version v1
 * @summary Audits PostProcessVolume Lumen global illumination and reflection quality overrides that can impact GPU frame time.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-post-process-lumen-ray-tracing-overrides
 */
/**
 * @begin check-post-process-lumen-ray-tracing-overrides
 * @summary Inspects PostProcessVolume Settings via FPropertyBridge for Lumen GI, Lumen Reflection, and Translucency type overrides.
 * @topic CodeMode
 */
TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

int32 LumenGIOverrideCount = 0;
int32 LumenReflectionOverrideCount = 0;
int32 TranslucencyOverrideCount = 0;
FJsonArray FlaggedVolumes;

for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	APostProcessVolume Vol = Volumes[Index];
	if (Vol == nullptr || !Vol.bEnabled)
	{
		continue;
	}

	FString SettingsText = CodeMode::Reflection::GetPropertyText(Vol, "Settings");
	bool bLumenGI = SettingsText.Contains("bOverride_LumenSceneLightingQuality=True") || SettingsText.Contains("bOverride_LumenFinalGatherQuality=True") || SettingsText.Contains("bOverride_DynamicGlobalIlluminationMethod=True");
	bool bLumenRefl = SettingsText.Contains("bOverride_LumenReflectionQuality=True") || SettingsText.Contains("bOverride_ReflectionMethod=True");
	bool bTranslucency = SettingsText.Contains("bOverride_TranslucencyType=True") || SettingsText.Contains("bOverride_RayTracingTranslucencyMaxRoughness=True");

	if (bLumenGI)
	{
		LumenGIOverrideCount += 1;
	}
	if (bLumenRefl)
	{
		LumenReflectionOverrideCount += 1;
	}
	if (bTranslucency)
	{
		TranslucencyOverrideCount += 1;
	}

	if (bLumenGI || bLumenRefl || bTranslucency)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Vol.GetActorNameOrLabel());
		Item.SetNumberField("priority", Vol.Priority);
		Item.SetBoolField("unbound", Vol.bUnbound);
		Item.SetBoolField("overridesLumenGI", bLumenGI);
		Item.SetBoolField("overridesLumenReflections", bLumenRefl);
		Item.SetBoolField("overridesTranslucency", bTranslucency);
		FlaggedVolumes.AddObject(Item);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} PostProcessVolumes: LumenGI={}, LumenRefl={}, Translucency={}.", Volumes.Num(), LumenGIOverrideCount, LumenReflectionOverrideCount, TranslucencyOverrideCount);

FJsonObject Report;
Report.SetNumberField("totalVolumes", Volumes.Num());
Report.SetNumberField("lumenGIOverrideCount", LumenGIOverrideCount);
Report.SetNumberField("lumenReflectionOverrideCount", LumenReflectionOverrideCount);
Report.SetNumberField("translucencyOverrideCount", TranslucencyOverrideCount);
Report.SetArrayField("flaggedVolumes", FlaggedVolumes);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

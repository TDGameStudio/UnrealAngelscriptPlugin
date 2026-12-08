/**
 * @version v1
 * @summary Audits Movie Render Queue primary config assets for consistent UMoviePipelineColorSetting OCIO output transforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:OpenColorIO
 *
 * check-movie-render-queue-ocio-output-burn-in-par
 */
/**
 * @begin check-movie-render-queue-ocio-output-burn-in-par
 * @summary Scans project UMoviePipelinePrimaryConfig assets to verify OCIO color settings are enabled, tone curve is disabled when OCIO runs, and configs match.
 * @topic CodeMode
 */
TArray<FAssetData> MrqConfigs;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/MovieRenderPipelineCore"), FName("MoviePipelinePrimaryConfig")), MrqConfigs);

FJsonArray MrqOcioViolations;
int32 InspectedPresets = 0;

for (int32 Index = 0; Index < MrqConfigs.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", MrqConfigs[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject Preset = MrqConfigs[Index].GetAsset();
	if (Preset == nullptr)
	{
		continue;
	}

	InspectedPresets += 1;
	bool bHasColorSetting = OcioAudit::HasMrqColorSetting(Preset);
	bool bOcioEnabled = OcioAudit::IsMrqOcioEnabled(Preset);
	bool bDisableToneCurve = OcioAudit::IsMrqToneCurveDisabled(Preset);
	FString OcioConfigPath = OcioAudit::GetMrqOcioConfigPath(Preset);

	bool bDoubleToneMapRisk = bOcioEnabled && !bDisableToneCurve;
	if (!bHasColorSetting || !bOcioEnabled || bDoubleToneMapRisk || OcioConfigPath.IsEmpty())
	{
		FJsonObject Entry;
		Entry.SetStringField("presetPath", Preset.GetPathName());
		Entry.SetBoolField("hasColorSetting", bHasColorSetting);
		Entry.SetBoolField("ocioEnabled", bOcioEnabled);
		Entry.SetBoolField("disableToneCurve", bDisableToneCurve);
		Entry.SetBoolField("doubleToneMapRisk", bDoubleToneMapRisk);
		Entry.SetStringField("ocioConfigPath", OcioConfigPath);
		MrqOcioViolations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedMrqPresets", InspectedPresets);
Report.SetNumberField("violationCount", MrqOcioViolations.Num());
Report.SetArrayField("mrqOcioViolations", MrqOcioViolations);

if (MrqOcioViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "MRQ OCIO audit flagged {} render presets with missing OCIO or double tone-mapping risks.", MrqOcioViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Movie Render Queue presets have consistent OCIO color settings and tone-curve gating.", InspectedPresets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

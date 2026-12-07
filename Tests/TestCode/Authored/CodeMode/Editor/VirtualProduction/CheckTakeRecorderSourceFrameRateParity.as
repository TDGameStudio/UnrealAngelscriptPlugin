/**
 * @version v1
 * @summary Audits UTakeRecorder preset sources and UTakeMetaData frame rates against target project cinematic frame rates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MediaTakeRecorder
 *
 * check-take-recorder-source-frame-rate-parity
 */
/**
 * @begin check-take-recorder-source-frame-rate-parity
 * @summary Inspects UTakePreset assets in the project to detect frame rate mismatches between UTakeMetaData and source recording tracks.
 * @topic CodeMode
 */
float32 TargetCinematicFps = 24.0f;
float32 FpsTolerance = 0.05f;

TArray<FAssetData> TakePresetAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/TakesCore", n"TakePreset"), TakePresetAssets);

FJsonArray RateMismatches;
int32 InspectedPresets = 0;

for (int32 Index = 0; Index < TakePresetAssets.Num(); ++Index)
{
	FString PackageStr = f"{TakePresetAssets[Index].PackageName}";
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject Preset = TakePresetAssets[Index].GetAsset();
	if (Preset == nullptr)
	{
		continue;
	}

	InspectedPresets += 1;
	float32 MetaFps = MediaAudit::GetTakePresetFrameRate(Preset);
	bool bLockFrameRate = MediaAudit::IsTakePresetFrameRateLocked(Preset);
	int32 EnabledSourceCount = MediaAudit::GetTakePresetEnabledSourceCount(Preset);

	if (FMath::Abs(MetaFps - TargetCinematicFps) > FpsTolerance || !bLockFrameRate || EnabledSourceCount == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("presetPath", Preset.GetPathName());
		Entry.SetNumberField("configuredFps", MetaFps);
		Entry.SetNumberField("targetFps", TargetCinematicFps);
		Entry.SetBoolField("frameRateLocked", bLockFrameRate);
		Entry.SetNumberField("enabledSourceCount", EnabledSourceCount);
		RateMismatches.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedTakePresets", InspectedPresets);
Report.SetNumberField("targetCinematicFps", TargetCinematicFps);
Report.SetNumberField("mismatchCount", RateMismatches.Num());
Report.SetArrayField("rateMismatches", RateMismatches);

if (RateMismatches.Num() > 0)
{
	Warning(f"Take Recorder frame rate audit flagged {RateMismatches.Num()} presets with rate drift, unlocked FPS, or empty sources.");
}
else
{
	Log(f"Verified {InspectedPresets} Take Recorder presets locked to {TargetCinematicFps} fps.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

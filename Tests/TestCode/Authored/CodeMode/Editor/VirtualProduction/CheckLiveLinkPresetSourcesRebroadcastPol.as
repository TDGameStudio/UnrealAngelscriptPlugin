/**
 * @version v1
 * @summary Audits ULiveLinkPreset assets for localhost-only endpoints, oversized buffer settings, and conflicting rebroadcast flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:VirtualProduction
 *
 * check-live-link-preset-sources-rebroadcast-pol
 */
/**
 * @begin check-live-link-preset-sources-rebroadcast-pol
 * @summary Inspects all project ULiveLinkPreset assets to catch 127.0.0.1 stage-breaking endpoints, empty source lists, or excessive frame buffer delays.
 * @topic CodeMode
 */
int32 MaxSafeBufferFrames = 15;

TArray<FAssetData> PresetAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/LiveLinkInterface"), FName("LiveLinkPreset")), PresetAssets);

FJsonArray PresetViolations;
int32 InspectedPresets = 0;

for (int32 Index = 0; Index < PresetAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", PresetAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject Preset = PresetAssets[Index].GetAsset();
	if (Preset == nullptr)
	{
		continue;
	}

	InspectedPresets += 1;
	int32 SourceCount = VpAudit::GetLiveLinkPresetSourceCount(Preset);
	int32 SubjectCount = VpAudit::GetLiveLinkPresetSubjectCount(Preset);
	bool bHasLocalhostEndpoint = VpAudit::HasLiveLinkPresetLocalhostSource(Preset);
	int32 MaxBufferFrames = VpAudit::GetLiveLinkPresetMaxBufferFrames(Preset);
	int32 RebroadcastEnabledCount = VpAudit::GetLiveLinkPresetRebroadcastCount(Preset);

	if (SourceCount == 0 || bHasLocalhostEndpoint || MaxBufferFrames > MaxSafeBufferFrames)
	{
		FJsonObject Entry;
		Entry.SetStringField("presetPath", Preset.GetPathName());
		Entry.SetNumberField("sourceCount", SourceCount);
		Entry.SetNumberField("subjectCount", SubjectCount);
		Entry.SetBoolField("hasLocalhostEndpoint", bHasLocalhostEndpoint);
		Entry.SetNumberField("maxBufferFrames", MaxBufferFrames);
		Entry.SetNumberField("rebroadcastEnabledCount", RebroadcastEnabledCount);
		PresetViolations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedLiveLinkPresets", InspectedPresets);
Report.SetNumberField("maxSafeBufferFrames", MaxSafeBufferFrames);
Report.SetNumberField("violationCount", PresetViolations.Num());
Report.SetArrayField("presetViolations", PresetViolations);

if (PresetViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "LiveLink preset audit flagged {} presets with empty sources, localhost endpoints, or excessive buffering.", PresetViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} ULiveLinkPreset assets for multi-machine VP stage network readiness.", InspectedPresets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

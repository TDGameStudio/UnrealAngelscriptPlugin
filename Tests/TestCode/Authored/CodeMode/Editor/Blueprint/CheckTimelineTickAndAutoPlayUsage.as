/**
 * @version v1
 * @summary Audits UK2Node_Timeline nodes for AutoPlay, Looping, IgnoreTimeDilation, and excessive per-Blueprint timeline counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-timeline-tick-and-auto-play-usage
 */
/**
 * @begin check-timeline-tick-and-auto-play-usage
 * @summary Inspects Timeline templates in Blueprints to surface always-ticking AutoPlay/Loop timelines and actors with high timeline density.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

FJsonArray FlaggedTimelines;
FJsonArray HighDensityBlueprints;
int32 AuditedBlueprints = 0;
int32 TotalTimelines = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintTimelineInfo> Timelines = BlueprintAudit::GetTimelines(PackagePath);
	TotalTimelines += Timelines.Num();

	if (Timelines.Num() >= 4)
	{
		FJsonObject DenseBp;
		DenseBp.SetStringField("package", PackagePath);
		DenseBp.SetNumberField("timelineCount", Timelines.Num());
		HighDensityBlueprints.AddObject(DenseBp);
	}

	for (int32 TlIdx = 0; TlIdx < Timelines.Num(); ++TlIdx)
	{
		FBlueprintTimelineInfo Info = Timelines[TlIdx];
		if (!Info.bAutoPlay && !Info.bLoop && !Info.bIgnoreTimeDilation)
		{
			continue;
		}

		FJsonObject Entry;
		Entry.SetStringField("package", PackagePath);
		Entry.SetStringField("timelineName", Info.TimelineName);
		Entry.SetNumberField("lengthSeconds", Info.TimelineLength);
		Entry.SetBoolField("autoPlay", Info.bAutoPlay);
		Entry.SetBoolField("loop", Info.bLoop);
		Entry.SetBoolField("ignoreTimeDilation", Info.bIgnoreTimeDilation);
		Entry.SetNumberField("trackCount", Info.TrackCount);
		FlaggedTimelines.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("totalTimelines", TotalTimelines);
Report.SetNumberField("flaggedTimelineCount", FlaggedTimelines.Num());
Report.SetNumberField("highDensityBlueprintCount", HighDensityBlueprints.Num());
Report.SetArrayField("flaggedTimelines", FlaggedTimelines);
Report.SetArrayField("highDensityBlueprints", HighDensityBlueprints);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Timelines across {} Blueprints: {} AutoPlay/Loop/Unscaled, {} high-density Blueprints.", TotalTimelines, AuditedBlueprints, FlaggedTimelines.Num(), HighDensityBlueprints.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

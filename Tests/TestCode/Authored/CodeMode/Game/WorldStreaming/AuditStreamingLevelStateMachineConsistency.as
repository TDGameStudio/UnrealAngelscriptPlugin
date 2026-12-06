/**
 * @version v1
 * @summary Audits all runtime ULevelStreaming instances for illegal state-machine combinations between loaded, visible, and requested flags.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:LevelStreaming
 *
 * audit-streaming-level-state-machine-consistency
 */
/**
 * @begin audit-streaming-level-state-machine-consistency
 * @summary Iterates World.GetStreamingLevels() at runtime to detect inconsistent loaded, visible, and null ULevel states.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for streaming level state-machine audit.");
}

TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
int32 TotalSublevels = StreamingLevels.Num();
int32 LoadedCount = 0;
int32 VisibleCount = 0;
int32 AnomalyCount = 0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < TotalSublevels; ++Idx)
{
	ULevelStreaming LevelStreaming = StreamingLevels[Idx];
	if (LevelStreaming == nullptr)
	{
		continue;
	}

	bool bIsLoaded = LevelStreaming.IsLevelLoaded();
	bool bIsVisible = LevelStreaming.IsLevelVisible();
	bool bShouldLoad = LevelStreaming.ShouldBeLoaded();
	bool bShouldBeVisible = LevelStreaming.ShouldBeVisible();
	ULevel LoadedLevel = LevelStreaming.GetLoadedLevel();

	if (bIsLoaded)
	{
		LoadedCount += 1;
	}
	if (bIsVisible)
	{
		VisibleCount += 1;
	}

	FJsonArray Issues;
	if (bIsVisible && !bIsLoaded)
	{
		Issues.AddString("visible-without-loaded-state");
	}
	if (bShouldBeVisible && !bShouldLoad)
	{
		Issues.AddString("requested-visible-while-not-requested-loaded");
	}
	if (bIsLoaded && LoadedLevel == nullptr)
	{
		Issues.AddString("loaded-flag-true-with-null-level-object");
	}
	if (!bIsLoaded && LoadedLevel != nullptr)
	{
		Issues.AddString("unloaded-flag-with-resident-level-pointer");
	}

	if (Issues.Num() > 0)
	{
		AnomalyCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("packageName", f"{LevelStreaming.GetWorldAssetPackageFName()}");
		Entry.SetStringField("streamingClass", f"{LevelStreaming.GetClass().GetName()}");
		Entry.SetBoolField("isLoaded", bIsLoaded);
		Entry.SetBoolField("isVisible", bIsVisible);
		Entry.SetBoolField("shouldBeLoaded", bShouldLoad);
		Entry.SetBoolField("shouldBeVisible", bShouldBeVisible);
		Entry.SetArrayField("issues", Issues);
		Anomalies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName());
Report.SetNumberField("totalSublevels", TotalSublevels);
Report.SetNumberField("loadedSublevels", LoadedCount);
Report.SetNumberField("visibleSublevels", VisibleCount);
Report.SetNumberField("anomalyCount", AnomalyCount);
Report.SetArrayField("anomalies", Anomalies);

Log(f"Streaming level state-machine audit: {TotalSublevels} sublevels, {LoadedCount} loaded, {VisibleCount} visible, {AnomalyCount} anomalies.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

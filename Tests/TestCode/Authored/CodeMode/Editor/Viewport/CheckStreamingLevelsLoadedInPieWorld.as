/**
 * @version v1
 * @summary Inspects persistent and streaming sublevels in the current world to verify which sublevels are loaded and visible during PIE or Editor preview.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:RuntimeDeepDebug
 *
 * check-streaming-levels-loaded-in-pie-world
 */
/**
 * @begin check-streaming-levels-loaded-in-pie-world
 * @summary Queries UWorld::GetPersistentLevel and GetStreamingLevels to report loaded, visible, and unloaded streaming sublevel counts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for streaming level audit.");
}

ULevel PersistentLevel = World.GetPersistentLevel();
TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();

int32 LoadedCount = 0;
int32 VisibleCount = 0;
FJsonArray Sublevels;

for (int32 Index = 0; Index < StreamingLevels.Num(); ++Index)
{
	ULevelStreaming StreamLevel = StreamingLevels[Index];
	if (StreamLevel == nullptr)
	{
		continue;
	}

	bool bLoaded = StreamLevel.IsLevelLoaded();
	bool bVisible = StreamLevel.IsLevelVisible();
	if (bLoaded)
	{
		LoadedCount += 1;
	}
	if (bVisible)
	{
		VisibleCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("packageName", StreamLevel.GetWorldAssetPackageName());
	Entry.SetBoolField("isLoaded", bLoaded);
	Entry.SetBoolField("isVisible", bVisible);
	Sublevels.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("hasPersistentLevel", PersistentLevel != nullptr);
Report.SetNumberField("streamingLevelCount", StreamingLevels.Num());
Report.SetNumberField("loadedSublevels", LoadedCount);
Report.SetNumberField("visibleSublevels", VisibleCount);
Report.SetArrayField("sublevels", Sublevels);

Log(f"World {World.GetName()} has {StreamingLevels.Num()} streaming sublevel(s): {LoadedCount} loaded, {VisibleCount} visible.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

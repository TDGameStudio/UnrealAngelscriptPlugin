/**
 * @version v1
 * @summary Audits all streaming levels in the current world, reporting package names, loaded and visible states, and per-level actor counts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-streaming-levels-actor-counts-and-states
 */
/**
 * @begin audit-streaming-levels-actor-counts-and-states
 * @summary Inspects World.GetStreamingLevels() and counts loaded actors per ULevel outer to build a structured streaming level health report.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for streaming levels audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);
TMap<FString, int32> ActorsPerLevelName;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetOuter() == nullptr)
	{
		continue;
	}

	FString LevelKey = Actor.GetOuter().GetPathName();
	int32 Count = 0;
	ActorsPerLevelName.Find(LevelKey, Count);
	ActorsPerLevelName.Add(LevelKey, Count + 1);
}

TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
FJsonArray LevelEntries;
int32 LoadedCount = 0;
int32 VisibleCount = 0;

for (int32 Index = 0; Index < StreamingLevels.Num(); ++Index)
{
	ULevelStreaming StreamLevel = StreamingLevels[Index];
	if (StreamLevel == nullptr)
	{
		continue;
	}

	bool bIsLoaded = StreamLevel.IsLevelLoaded();
	bool bIsVisible = StreamLevel.IsLevelVisible();
	if (bIsLoaded)
	{
		LoadedCount += 1;
	}
	if (bIsVisible)
	{
		VisibleCount += 1;
	}

	int32 ActorCount = 0;
	ULevel LoadedLevel = StreamLevel.GetLoadedLevel();
	if (LoadedLevel != nullptr)
	{
		ActorsPerLevelName.Find(LoadedLevel.GetPathName(), ActorCount);
	}

	FJsonObject Entry;
	Entry.SetStringField("packageName", f"{StreamLevel.GetWorldAssetPackageName()}");
	Entry.SetBoolField("isLoaded", bIsLoaded);
	Entry.SetBoolField("isVisible", bIsVisible);
	Entry.SetBoolField("shouldBeLoaded", StreamLevel.ShouldBeLoaded());
	Entry.SetNumberField("actorCount", ActorCount);
	LevelEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("streamingLevelCount", StreamingLevels.Num());
Report.SetNumberField("loadedLevelCount", LoadedCount);
Report.SetNumberField("visibleLevelCount", VisibleCount);
Report.SetArrayField("streamingLevels", LevelEntries);

Log(f"Audited {StreamingLevels.Num()} streaming levels ({LoadedCount} loaded, {VisibleCount} visible).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

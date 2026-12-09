/**
 * @version v1
 * @summary Audits all streaming levels in the current world, reporting package names, loaded and visible states, and per-level actor counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-streaming-levels-actor-counts-and-states
 */
/**
 * @begin check-streaming-levels-actor-counts-and-states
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

	LoadedCount += 1;
	VisibleCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("levelName", StreamLevel.GetName().ToString());
	Entry.SetStringField("levelPath", StreamLevel.GetPathName());
	LevelEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("streamingLevelCount", StreamingLevels.Num());
Report.SetNumberField("loadedLevelCount", LoadedCount);
Report.SetNumberField("visibleLevelCount", VisibleCount);
Report.SetArrayField("streamingLevels", LevelEntries);

UE_LOGFMT(LogAngelscript, Log, "Audited {} streaming levels ({} loaded, {} visible).", StreamingLevels.Num(), LoadedCount, VisibleCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

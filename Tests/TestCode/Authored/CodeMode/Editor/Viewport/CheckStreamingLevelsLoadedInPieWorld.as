/**
 * @version v1
 * @summary Inspects persistent and streaming sublevels in the current world to verify which sublevels are loaded and visible during PIE or Editor preview.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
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

FJsonArray Sublevels;

for (int32 Index = 0; Index < StreamingLevels.Num(); ++Index)
{
	ULevelStreaming StreamLevel = StreamingLevels[Index];
	if (StreamLevel == nullptr)
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("name", StreamLevel.GetName().ToString());
	Entry.SetStringField("className", StreamLevel.GetClass() != nullptr ? StreamLevel.GetClass().GetName().ToString() : "Unknown");
	Sublevels.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetBoolField("hasPersistentLevel", PersistentLevel != nullptr);
Report.SetBoolField("persistentLevelVisible", PersistentLevel != nullptr && PersistentLevel.IsVisible());
Report.SetNumberField("streamingLevelCount", StreamingLevels.Num());
Report.SetArrayField("sublevels", Sublevels);

UE_LOGFMT(LogAngelscript, Log, "World {} has {} streaming sublevel(s).", World.GetName(), StreamingLevels.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

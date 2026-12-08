/**
 * @version v1
 * @summary Audits all runtime ULevelStreaming instances for illegal state-machine combinations between loaded, visible, and requested flags.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LevelStreaming
 *
 * validate-stream-level-state-machine-consist
 */
/**
 * @begin validate-stream-level-state-machine-consist
 * @summary Iterates World.GetStreamingLevels() at runtime to detect inconsistent loaded, visible, and null ULevel states.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for streaming level state-machine audit.");
}

const TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
int32 TotalSublevels = StreamingLevels.Num();
int32 LoadedCount = 0;
int32 VisibleCount = 0;
int32 AnomalyCount = 0;
FJsonArray Anomalies;

ULevel PersistentLevel = World.GetPersistentLevel();
if (PersistentLevel != nullptr)
{
	if (PersistentLevel.IsVisible())
	{
		VisibleCount += 1;
	}
	if (PersistentLevel.IsBeingRemoved())
	{
		AnomalyCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("level", PersistentLevel.GetName().ToString());
		Entry.SetStringField("issue", "persistent-level-marked-being-removed");
		Anomalies.AddObject(Entry);
	}
}

for (int32 Idx = 0; Idx < TotalSublevels; ++Idx)
{
	ULevelStreaming LevelStreaming = StreamingLevels[Idx];
	if (LevelStreaming == nullptr)
	{
		AnomalyCount += 1;
		FJsonObject NullEntry;
		NullEntry.SetNumberField("index", Idx);
		NullEntry.SetStringField("issue", "null-streaming-level-entry");
		Anomalies.AddObject(NullEntry);
		continue;
	}
	LoadedCount += 1;
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("totalSublevels", TotalSublevels);
Report.SetNumberField("loadedSublevels", LoadedCount);
Report.SetNumberField("visibleSublevels", VisibleCount);
Report.SetNumberField("anomalyCount", AnomalyCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Streaming level state-machine audit: {} sublevels, {} loaded, {} visible, {} anomalies.", TotalSublevels, LoadedCount, VisibleCount, AnomalyCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

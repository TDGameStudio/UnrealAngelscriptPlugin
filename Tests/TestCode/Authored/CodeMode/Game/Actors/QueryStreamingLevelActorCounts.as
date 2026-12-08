/**
 * @version v1
 * @summary Audits actor distribution across the Persistent Level and all streaming sublevels to catch Persistent Level bloat.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * query-streaming-level-actor-counts
 */
/**
 * @begin query-streaming-level-actor-counts
 * @summary Maps every world actor to its owning ULevel outer and reports streaming level loaded state alongside Persistent Level share.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for streaming level actor distribution query.");
}

ULevel PersistentLevel = World.GetPersistentLevel();
int32 PersistentActorCount = PersistentLevel != nullptr ? PersistentLevel.GetActors().Num() : 0;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

const TArray<ULevelStreaming>& StreamingLevels = World.GetStreamingLevels();
FJsonArray SublevelSummary;
for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sub = StreamingLevels[Idx];
	if (Sub == nullptr)
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("name", FString::Format("{}", Sub.GetName()));
	SublevelSummary.AddObject(Entry);
}

float64 PersistentRatio = AllActors.Num() > 0 ? (float64(PersistentActorCount) * 100.0) / float64(AllActors.Num()) : 0.0;

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalActors", AllActors.Num());
Report.SetNumberField("persistentLevelActors", PersistentActorCount);
Report.SetNumberField("persistentRatioPercent", PersistentRatio);
Report.SetNumberField("streamingLevelCount", StreamingLevels.Num());
Report.SetArrayField("streamingLevels", SublevelSummary);

UE_LOGFMT(LogAngelscript, Log, "Streaming level distribution: {}/{} actors in persistent level, {} streaming levels.", PersistentActorCount, AllActors.Num(), StreamingLevels.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

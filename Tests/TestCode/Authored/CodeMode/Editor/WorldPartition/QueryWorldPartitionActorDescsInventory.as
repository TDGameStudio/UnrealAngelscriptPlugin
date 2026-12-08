/**
 * @version v1
 * @summary Inventories all loaded world actors to report class distribution, persistent versus streaming split, and streaming level counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * query-wp-actor-descs-inventory
 */
/**
 * @begin query-wp-actor-descs-inventory
 * @summary Enumerates loaded world actors and summarizes persistent versus streamed level membership and class distribution.
 * @topic CodeMode
 */
UWorld World = CodeMode::GetWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition inventory.");
}

ULevel PersistentLevel = World.GetPersistentLevel();
TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 PersistentCount = 0;
int32 StreamedCount = 0;
TMap<FString, int32> ClassHistogram;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	if (Actor.GetOuter() == PersistentLevel)
	{
		PersistentCount += 1;
	}
	else
	{
		StreamedCount += 1;
	}

	FString ClassKey = Actor.GetClass().GetName().ToString();
	int32 PrevClassCount = 0;
	ClassHistogram.Find(ClassKey, PrevClassCount);
	ClassHistogram.Add(ClassKey, PrevClassCount + 1);
}

FJsonObject ClassJson;
TArray<FString> ClassKeys;
ClassHistogram.GetKeys(ClassKeys);
for (int32 KeyIdx = 0; KeyIdx < ClassKeys.Num(); ++KeyIdx)
{
	int32 Count = 0;
	if (ClassHistogram.Find(ClassKeys[KeyIdx], Count))
	{
		ClassJson.SetNumberField(ClassKeys[KeyIdx], Count);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("streamingLevelCount", StreamingLevels.Num());
Report.SetNumberField("totalActors", AllActors.Num());
Report.SetNumberField("persistentActorCount", PersistentCount);
Report.SetNumberField("streamedActorCount", StreamedCount);
Report.SetObjectField("classCounts", ClassJson);

UE_LOGFMT(LogAngelscript, Log, "World actor inventory: {} total ({} persistent, {} streamed, {} streaming levels).", AllActors.Num(), PersistentCount, StreamedCount, StreamingLevels.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

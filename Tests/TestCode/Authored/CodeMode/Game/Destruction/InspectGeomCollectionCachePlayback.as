/**
 * @version v1
 * @summary Audits ChaosCacheManager actors and GeometryCollection cache playback states to catch unintended runtime recording or desynced timelines.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosDestruction
 *
 * inspect-geom-collection-cache-playback
 */
/**
 * @begin inspect-geom-collection-cache-playback
 * @summary Inspects AChaosCacheManager actors for active Record mode in runtime sessions, missing cache collections, and out-of-range playback times.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for ChaosCacheManager playback state audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 ManagerCount = 0;
int32 RecordingManagers = 0;
int32 InvalidCacheManagers = 0;
FJsonArray Issues;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr || !ChaosDestructionDebug::IsChaosCacheManager(Actor))
	{
		continue;
	}

	ManagerCount++;
	FChaosCacheManagerState State = ChaosDestructionDebug::GetCacheManagerState(Actor);
	bool bRecording = State.CacheModeName == "Record";
	bool bMissingCollection = !State.bHasCacheCollection;
	bool bNegativeStartTime = State.StartTime < 0.0f;

	if (bRecording)
	{
		RecordingManagers++;
	}
	if (bMissingCollection || bNegativeStartTime)
	{
		InvalidCacheManagers++;
	}

	if (bRecording || bMissingCollection || bNegativeStartTime)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("cacheMode", State.CacheModeName);
		Item.SetBoolField("hasCacheCollection", State.bHasCacheCollection);
		Item.SetNumberField("observedComponentCount", State.ObservedComponentCount);
		Item.SetNumberField("startTime", State.StartTime);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("cacheManagerCount", ManagerCount);
Report.SetNumberField("recordingManagers", RecordingManagers);
Report.SetNumberField("invalidCacheManagers", InvalidCacheManagers);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} ChaosCacheManager runtime issues ({} actively recording).", Issues.Num(), RecordingManagers);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} ChaosCacheManager actors with valid runtime playback states.", ManagerCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

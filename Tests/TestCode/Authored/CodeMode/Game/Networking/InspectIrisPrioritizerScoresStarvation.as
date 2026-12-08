/**
 * @version v1
 * @summary Audit Iris UNetObjectPrioritizer configurations and per-connection starvation counters to spot bandwidth-starved actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-iris-prioritizer-scores-starvation
 */
/**
 * @begin inspect-iris-prioritizer-scores-starvation
 * @summary Inspect active Iris prioritizers and report actors that have exceeded the maximum consecutive skipped-update threshold.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris prioritizer starvation audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr || NetDriver.GetReplicationSystem() == nullptr)
{
	Throw("Requires an active UNetDriver with Iris UReplicationSystem enabled.");
}

const int32 StarvationFrameThreshold = 30;
UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
TArray<FIrisPrioritizerStarvationStat> Stats;
IrisDebug::CollectPrioritizerStarvationStats(RepSystem, Stats);

int32 StarvedObjectCount = 0;
int32 MaxSkippedFrames = 0;
FJsonArray StarvedObjects;

for (int32 Index = 0; Index < Stats.Num(); ++Index)
{
	FIrisPrioritizerStarvationStat Stat = Stats[Index];
	if (Stat.ConsecutiveSkippedFrames > MaxSkippedFrames)
	{
		MaxSkippedFrames = Stat.ConsecutiveSkippedFrames;
	}

	if (Stat.ConsecutiveSkippedFrames >= StarvationFrameThreshold)
	{
		StarvedObjectCount += 1;
		FJsonObject Item;
		Item.SetStringField("object", Stat.ObjectName);
		Item.SetStringField("prioritizer", Stat.PrioritizerName);
		Item.SetNumberField("lastPriorityScore", Stat.LastPriorityScore);
		Item.SetNumberField("consecutiveSkippedFrames", Stat.ConsecutiveSkippedFrames);
		StarvedObjects.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("evaluatedObjects", Stats.Num());
Report.SetNumberField("maxConsecutiveSkippedFrames", MaxSkippedFrames);
Report.SetNumberField("starvedObjectCount", StarvedObjectCount);
Report.SetArrayField("starvedObjects", StarvedObjects);

UE_LOGFMT(LogAngelscript, Log, "Iris prioritizer audit: {} objects evaluated, max skipped frames={}, {} starved >= {} frames.", Stats.Num(), MaxSkippedFrames, StarvedObjectCount, StarvationFrameThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

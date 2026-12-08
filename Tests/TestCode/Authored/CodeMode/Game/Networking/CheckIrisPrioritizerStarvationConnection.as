/**
 * @version v1
 * @summary Profile per-connection Iris prioritizer starvation queues to identify actors delayed beyond acceptable frame budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-iris-prioritizer-starvation-connection
 */
/**
 * @begin check-iris-prioritizer-starvation-connection
 * @summary Query per-connection UNetObjectPrioritizer wait-frame counters to pinpoint bandwidth-starved clients and neglected actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for per-connection Iris prioritizer starvation audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
if (RepSystem == nullptr)
{
	Throw("Iris UReplicationSystem is not active.");
}

const int32 StarvationFrameThreshold = 15;
TArray<FIrisConnectionStarvationStat> ConnStats = IrisDebug::GetPrioritizerStarvationByConnection(RepSystem, StarvationFrameThreshold);

int32 TotalStarvedObjects = 0;
int32 WorstWaitFrames = 0;
FJsonArray StarvedClients;

for (int32 Idx = 0; Idx < ConnStats.Num(); ++Idx)
{
	FIrisConnectionStarvationStat Stat = ConnStats[Idx];
	TotalStarvedObjects += Stat.StarvedObjectCount;
	if (Stat.MaxWaitFrames > WorstWaitFrames)
	{
		WorstWaitFrames = Stat.MaxWaitFrames;
	}

	if (Stat.StarvedObjectCount > 0)
	{
		FJsonObject Entry;
		Entry.SetNumberField("connectionId", Stat.ConnectionId);
		Entry.SetStringField("playerName", Stat.PlayerName);
		Entry.SetNumberField("starvedObjectCount", Stat.StarvedObjectCount);
		Entry.SetNumberField("maxWaitFrames", Stat.MaxWaitFrames);
		Entry.SetStringField("mostStarvedClass", Stat.MostStarvedClassName);
		Entry.SetNumberField("accumulatedPriorityMax", Stat.MaxAccumulatedPriority);
		StarvedClients.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("starvationFrameThreshold", StarvationFrameThreshold);
Report.SetNumberField("connectionsEvaluated", ConnStats.Num());
Report.SetNumberField("totalStarvedObjects", TotalStarvedObjects);
Report.SetNumberField("worstWaitFrames", WorstWaitFrames);
Report.SetArrayField("starvedClients", StarvedClients);

UE_LOGFMT(LogAngelscript, Log, "Iris prioritizer starvation (>={} frames): {}/{} clients affected, total={}, worst={} frames.", StarvationFrameThreshold, StarvedClients.Num(), ConnStats.Num(), TotalStarvedObjects, WorstWaitFrames);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

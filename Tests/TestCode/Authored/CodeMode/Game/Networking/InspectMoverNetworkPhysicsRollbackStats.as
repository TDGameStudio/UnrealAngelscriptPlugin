/**
 * @version v1
 * @summary Inspect UNetworkPhysicsSystem rewind depths, resimulation counts, and input buffer slack on networked physics actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-mover-network-physics-rollback-stats
 */
/**
 * @begin inspect-mover-network-physics-rollback-stats
 * @summary Query NetworkPhysicsSystem and Chaos resimulation telemetry to detect excessive physics rewind cost on replicated vehicles or pawns.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for network physics rollback audit.");
}

const int32 MaxHealthyRewindFrames = 6;
TArray<FNetworkPhysicsRollbackStat> RollbackStats = ChaosDebug::GetNetworkPhysicsRollbackStats(World);

int32 TotalResimulations = 0;
int32 MaxRewindDepthObserved = 0;
int32 InputBufferStarvedActors = 0;
FJsonArray HeavyRollbackActors;

for (int32 RIdx = 0; RIdx < RollbackStats.Num(); ++RIdx)
{
	FNetworkPhysicsRollbackStat Stat = RollbackStats[RIdx];
	TotalResimulations += Stat.ResimulationCountLastMinute;
	if (Stat.MaxRewindFrameDepth > MaxRewindDepthObserved)
	{
		MaxRewindDepthObserved = Stat.MaxRewindFrameDepth;
	}
	if (Stat.InputBufferUnderrunCount > 0)
	{
		InputBufferStarvedActors += 1;
	}

	if (Stat.MaxRewindFrameDepth > MaxHealthyRewindFrames || Stat.ResimulationCountLastMinute >= 30 || Stat.InputBufferUnderrunCount > 0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Stat.ActorName);
		Item.SetStringField("class", Stat.ActorClassName);
		Item.SetNumberField("resimulationsLastMinute", Stat.ResimulationCountLastMinute);
		Item.SetNumberField("maxRewindFrames", Stat.MaxRewindFrameDepth);
		Item.SetNumberField("avgResimCostMs", Stat.AvgResimulationTimeMs);
		Item.SetNumberField("inputUnderruns", Stat.InputBufferUnderrunCount);
		HeavyRollbackActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("networkedPhysicsActors", RollbackStats.Num());
Report.SetNumberField("totalResimulationsLastMinute", TotalResimulations);
Report.SetNumberField("maxRewindDepthObserved", MaxRewindDepthObserved);
Report.SetNumberField("inputStarvedActorCount", InputBufferStarvedActors);
Report.SetArrayField("heavyRollbackActors", HeavyRollbackActors);

UE_LOGFMT(LogAngelscript, Log, "Network physics rollbacks: {} actors, {} resims/min, maxRewind={} frames, {} input-starved.", RollbackStats.Num(), TotalResimulations, MaxRewindDepthObserved, InputBufferStarvedActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Audits Chaos broadphase spatial acceleration AABBTree depth, dirty element queue length, and leaf occupancy.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * profile-chaos-broadphase-accel-depth
 */
/**
 * @begin profile-chaos-broadphase-accel-depth
 * @summary Inspects Chaos spatial acceleration statistics on the active solver to catch broadphase rebuild stalls caused by mass teleports.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos broadphase audit.");
}

Chaos::FPBDRigidsSolver Solver = World.GetPhysicsScene().GetSolver();
FChaosBroadphaseStats Stats = ChaosDebug::GetSpatialAccelerationStats(Solver);

bool bTreeTooDeep = Stats.MaxTreeDepth > 24;
bool bDirtyBacklog = Stats.DirtyElementCount > 256;
bool bNeedsAttention = bTreeTooDeep || bDirtyBacklog || Stats.LastRebuildMs > 2.5;

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalElements", Stats.TotalElements);
Report.SetNumberField("dynamicTreeLeaves", Stats.DynamicLeafCount);
Report.SetNumberField("staticTreeLeaves", Stats.StaticLeafCount);
Report.SetNumberField("maxTreeDepth", Stats.MaxTreeDepth);
Report.SetNumberField("dirtyElementCount", Stats.DirtyElementCount);
Report.SetNumberField("lastRebuildMs", Stats.LastRebuildMs);
Report.SetBoolField("treeTooDeep", bTreeTooDeep);
Report.SetBoolField("dirtyBacklogHigh", bDirtyBacklog);

if (bNeedsAttention)
{
	UE_LOGFMT(LogAngelscript, Warning, "Chaos broadphase pressure: depth={}, dirty={}, rebuild={} ms.", Stats.MaxTreeDepth, Stats.DirtyElementCount, Stats.LastRebuildMs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Chaos broadphase AABBTree healthy: {} elements, max depth {}.", Stats.TotalElements, Stats.MaxTreeDepth);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

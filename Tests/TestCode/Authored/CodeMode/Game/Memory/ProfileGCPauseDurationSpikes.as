/**
 * @version v1
 * @summary Audit recent garbage collection pause durations across mark, sweep, and purge phases to detect frame-budget hitch spikes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-gc-pause-duration-spikes
 */
/**
 * @begin profile-gc-pause-duration-spikes
 * @summary Queries GCDebug::GetLastGCStats() for reachability mark, unhash, and destroy timings and flags pauses exceeding the 8ms target budget.
 * @topic CodeMode
 */
FGCPerformanceStats GCStats = GCDebug::GetLastGCStats();

float MarkMs = GCStats.MarkTimeMs;
float SweepMs = GCStats.SweepTimeMs;
float ClusterVerifyMs = GCStats.ClusterVerifyTimeMs;
float IncrementalPurgeMs = GCStats.IncrementalPurgeTimeMs;
float TotalHitchMs = MarkMs + SweepMs + ClusterVerifyMs;
float FrameHitchBudgetMs = 8.0f;
bool bOverBudget = TotalHitchMs > FrameHitchBudgetMs;

FJsonObject Report;
Report.SetNumberField("gcCountTotal", GCStats.TotalGCCount);
Report.SetNumberField("markTimeMs", MarkMs);
Report.SetNumberField("sweepTimeMs", SweepMs);
Report.SetNumberField("clusterVerifyTimeMs", ClusterVerifyMs);
Report.SetNumberField("incrementalPurgeTimeMs", IncrementalPurgeMs);
Report.SetNumberField("totalBlockingHitchMs", TotalHitchMs);
Report.SetNumberField("budgetMs", FrameHitchBudgetMs);
Report.SetNumberField("objectsVisitedLastGC", GCStats.ObjectsVisited);
Report.SetNumberField("objectsFreedLastGC", GCStats.ObjectsFreed);
Report.SetBoolField("exceededHitchBudget", bOverBudget);

if (bOverBudget)
{
	UE_LOGFMT(LogAngelscript, Warning, "GC pause hitch exceeded budget: {} ms (mark {} ms, sweep {} ms) > {} ms.", TotalHitchMs, MarkMs, SweepMs, FrameHitchBudgetMs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GC pause within budget: {} ms total blocking ({} visited, {} freed).", TotalHitchMs, GCStats.ObjectsVisited, GCStats.ObjectsFreed);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

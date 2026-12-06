/**
 * @version v1
 * @summary Audit the incremental BeginDestroy and FinishDestroy queue backlog to detect delayed memory reclamation across frames.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-incremental-destroy-backlog
 */
/**
 * @begin check-incremental-destroy-backlog
 * @summary Queries GCDebug::GetIncrementalPurgeState() for pending destroy queue length, stalled frames, and render-fence wait counts.
 * @topic CodeMode
 */
FIncrementalPurgeStats PurgeStats = GCDebug::GetIncrementalPurgeState();

bool bPurgeInProgress = PurgeStats.bIsIncrementalPurgeInProgress;
int32 PendingDestroyCount = PurgeStats.PendingDestroyObjectCount;
int32 WaitingForRenderFenceCount = PurgeStats.WaitingForRenderFenceCount;
int32 FramesSincePurgeStart = PurgeStats.FramesSincePurgeStart;
float LastSliceTimeMs = PurgeStats.LastSliceDurationMs;

bool bBacklogAlert = PendingDestroyCount > 2000 || FramesSincePurgeStart > 30;

FJsonObject Report;
Report.SetBoolField("isIncrementalPurgeInProgress", bPurgeInProgress);
Report.SetNumberField("pendingDestroyObjectCount", PendingDestroyCount);
Report.SetNumberField("waitingForRenderFenceCount", WaitingForRenderFenceCount);
Report.SetNumberField("framesSincePurgeStart", FramesSincePurgeStart);
Report.SetNumberField("lastSliceDurationMs", LastSliceTimeMs);
Report.SetBoolField("backlogAlert", bBacklogAlert);

if (bBacklogAlert)
{
	Warning(f"Incremental destroy backlog alert: {PendingDestroyCount} objects pending over {FramesSincePurgeStart} frames ({WaitingForRenderFenceCount} waiting on render fence).");
}
else
{
	Log(f"Incremental destroy queue healthy: {PendingDestroyCount} pending objects, {FramesSincePurgeStart} frames elapsed, last slice {LastSliceTimeMs} ms.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

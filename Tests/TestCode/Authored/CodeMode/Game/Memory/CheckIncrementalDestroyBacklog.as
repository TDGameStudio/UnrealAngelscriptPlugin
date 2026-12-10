/**
 * @summary Audit the incremental BeginDestroy and FinishDestroy queue backlog to detect delayed memory reclamation across frames.
 * @topic CodeMode, GameTest, Game, Memory, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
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
	UE_LOGFMT(LogAngelscript, Warning, "Incremental destroy backlog alert: {} objects pending over {} frames ({} waiting on render fence).", PendingDestroyCount, FramesSincePurgeStart, WaitingForRenderFenceCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Incremental destroy queue healthy: {} pending objects, {} frames elapsed, last slice {} ms.", PendingDestroyCount, FramesSincePurgeStart, LastSliceTimeMs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

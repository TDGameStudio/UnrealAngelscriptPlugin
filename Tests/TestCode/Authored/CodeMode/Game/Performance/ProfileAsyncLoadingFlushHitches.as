/**
 * @version v1
 * @summary Audit runtime asynchronous package loader queues and synchronous FlushAsyncLoading hitch durations during gameplay.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-async-loading-flush-hitches
 */
/**
 * @begin profile-async-loading-flush-hitches
 * @summary Inspects AsyncLoadingDebug loader queue depth, sync load counts, and recent FlushAsyncLoading hitch durations to flag streaming stalls.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for async loading hitch audit.");
}

auto LoaderStats = AsyncLoadingDebug::GetLoaderStats();
bool bSyncHitchDetected = LoaderStats.LastFlushDurationMs >= 10.0 || LoaderStats.SyncLoadCount > 0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("numQueuedPackages", LoaderStats.NumQueuedPackages);
Report.SetNumberField("numAsyncLoadingPackages", LoaderStats.NumAsyncLoadingPackages);
Report.SetNumberField("syncLoadCount", LoaderStats.SyncLoadCount);
Report.SetNumberField("lastFlushDurationMs", LoaderStats.LastFlushDurationMs);
Report.SetNumberField("maxObservedFlushDurationMs", LoaderStats.MaxFlushDurationMs);
Report.SetStringField("lastSyncLoadedPackage", LoaderStats.LastSyncLoadedPackage);
Report.SetBoolField("syncHitchRiskDetected", bSyncHitchDetected);

if (bSyncHitchDetected)
{
	UE_LOGFMT(LogAngelscript, Warning, "Async loader hitch risk: {} sync loads, last flush={} ms ({}).", LoaderStats.SyncLoadCount, LoaderStats.LastFlushDurationMs, LoaderStats.LastSyncLoadedPackage);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Async loader healthy: {} queued, {} loading, 0 sync loads.", LoaderStats.NumQueuedPackages, LoaderStats.NumAsyncLoadingPackages);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

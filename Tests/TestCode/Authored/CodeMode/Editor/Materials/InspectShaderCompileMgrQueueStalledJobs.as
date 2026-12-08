/**
 * @version v1
 * @summary Queries FShaderCompilingManager queue telemetry to diagnose pending shader jobs, worker utilization, and stalled material compiles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-shader-compile-mgr-queue-stalled-jobs
 */
/**
 * @begin inspect-shader-compile-mgr-queue-stalled-jobs
 * @summary Reads FShaderCompilingManager live job queue counts, active worker threads, and top queued material shader maps.
 * @topic CodeMode
 */
FShaderCompilerQueueStats QueueStats = ShaderCompiler::GetQueueStats();
TArray<FPendingMaterialShaderMapInfo> PendingMaps;
ShaderCompiler::GetTopPendingMaterialMaps(15, PendingMaps);

FJsonArray PendingList;
for (int32 Index = 0; Index < PendingMaps.Num(); ++Index)
{
	FPendingMaterialShaderMapInfo Info = PendingMaps[Index];
	FJsonObject Entry;
	Entry.SetStringField("materialPath", Info.MaterialPath);
	Entry.SetStringField("shaderPlatform", Info.ShaderPlatformName);
	Entry.SetNumberField("remainingJobs", Info.RemainingJobs);
	Entry.SetNumberField("elapsedWaitSeconds", Info.ElapsedWaitSeconds);
	PendingList.AddObject(Entry);
}

bool bHasBacklog = QueueStats.NumRemainingJobs > 250;
bool bHasStalledWorker = QueueStats.LongestActiveJobSeconds > 60.0f;

FJsonObject Report;
Report.SetNumberField("remainingJobs", QueueStats.NumRemainingJobs);
Report.SetNumberField("activeWorkerThreads", QueueStats.NumActiveWorkers);
Report.SetNumberField("maxWorkerThreads", QueueStats.MaxWorkerThreads);
Report.SetNumberField("completedJobsThisSession", QueueStats.TotalCompletedJobs);
Report.SetNumberField("averageJobDurationMs", QueueStats.AverageJobDurationMs);
Report.SetNumberField("longestActiveJobSeconds", QueueStats.LongestActiveJobSeconds);
Report.SetBoolField("hasBacklog", bHasBacklog);
Report.SetBoolField("hasStalledWorker", bHasStalledWorker);
Report.SetArrayField("topPendingMaterialMaps", PendingList);

if (bHasStalledWorker || bHasBacklog)
{
	UE_LOGFMT(LogAngelscript, Warning, "Shader compiler reports {} pending jobs across {} workers (longest active: {}s).", QueueStats.NumRemainingJobs, QueueStats.NumActiveWorkers, QueueStats.LongestActiveJobSeconds);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Shader compiler queue healthy: {} remaining jobs, {} completed.", QueueStats.NumRemainingJobs, QueueStats.TotalCompletedJobs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

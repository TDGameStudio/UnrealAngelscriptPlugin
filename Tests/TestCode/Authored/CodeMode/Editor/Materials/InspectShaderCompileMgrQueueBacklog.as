/**
 * @version v1
 * @summary Queries FShaderCompilingManager to diagnose active shader compilation queue depth, worker utilization, and stalled material jobs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-shader-compile-mgr-queue-backlog
 */
/**
 * @begin inspect-shader-compile-mgr-queue-backlog
 * @summary Snapshots FShaderCompilingManager live pending job counts, worker thread count, and top slow shader map compilations into JSON.
 * @topic CodeMode
 */
FShaderCompilerSnapshot Snapshot = ShaderCompilerDebug::CaptureQueueSnapshot();

FJsonArray PendingMaterials;
int32 MaxSamples = FMath::Min(Snapshot.TopPendingMaterialNames.Num(), 20);
for (int32 Index = 0; Index < MaxSamples; ++Index)
{
	FJsonObject Entry;
	Entry.SetStringField("materialName", Snapshot.TopPendingMaterialNames[Index]);
	Entry.SetNumberField("pendingJobs", Snapshot.TopPendingMaterialJobCounts[Index]);
	PendingMaterials.AddObject(Entry);
}

bool bIsBacklogged = Snapshot.NumRemainingJobs > 500 || Snapshot.LongestActiveJobSeconds > 30.0f;

FJsonObject Report;
Report.SetNumberField("numRemainingJobs", Snapshot.NumRemainingJobs);
Report.SetNumberField("numPendingJobs", Snapshot.NumPendingJobs);
Report.SetNumberField("numActiveWorkerThreads", Snapshot.NumWorkerThreads);
Report.SetNumberField("longestActiveJobSeconds", Snapshot.LongestActiveJobSeconds);
Report.SetBoolField("isCompiling", Snapshot.bIsCompiling);
Report.SetBoolField("isBacklogged", bIsBacklogged);
Report.SetArrayField("topPendingMaterials", PendingMaterials);

if (bIsBacklogged)
{
	UE_LOGFMT(LogAngelscript, Warning, "Shader compiler backlog detected: {} remaining jobs across {} workers.", Snapshot.NumRemainingJobs, Snapshot.NumWorkerThreads);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Shader compiler queue healthy: {} remaining jobs.", Snapshot.NumRemainingJobs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

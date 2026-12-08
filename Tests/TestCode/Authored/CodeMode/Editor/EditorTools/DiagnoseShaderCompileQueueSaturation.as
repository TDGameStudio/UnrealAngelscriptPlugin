/**
 * @version v1
 * @summary Queries FShaderCompilingManager queue depth, local worker count, and active compilation state to diagnose editor shader compile saturation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * diagnose-shader-compile-queue-saturation
 */
/**
 * @begin diagnose-shader-compile-queue-saturation
 * @summary Inspects FShaderCompilingManager remaining jobs, pending jobs, and local worker pool utilization to flag compile bottlenecks.
 * @topic CodeMode
 */
int32 RemainingJobs = ShaderCompilingManager::GetNumRemainingJobs();
int32 PendingJobs = ShaderCompilingManager::GetNumPendingJobs();
int32 LocalWorkers = ShaderCompilingManager::GetNumLocalWorkers();
bool bIsCompiling = ShaderCompilingManager::IsCompiling();
bool bHasShaderJobs = ShaderCompilingManager::HasShaderJobs();

float32 JobsPerWorker = LocalWorkers > 0 ? float32(RemainingJobs) / float32(LocalWorkers) : float32(RemainingJobs);
FString SaturationState = "Idle";
if (RemainingJobs > 500)
{
	SaturationState = "HeavyBacklog";
	UE_LOGFMT(LogAngelscript, Warning, "Shader compiler queue heavily saturated: {} remaining jobs across {} local workers.", RemainingJobs, LocalWorkers);
}
else if (RemainingJobs > 0)
{
	SaturationState = "Active";
}

FJsonObject Report;
Report.SetBoolField("isCompiling", bIsCompiling);
Report.SetBoolField("hasShaderJobs", bHasShaderJobs);
Report.SetNumberField("remainingJobs", RemainingJobs);
Report.SetNumberField("pendingJobs", PendingJobs);
Report.SetNumberField("localWorkers", LocalWorkers);
Report.SetNumberField("jobsPerWorker", JobsPerWorker);
Report.SetStringField("saturationState", SaturationState);

UE_LOGFMT(LogAngelscript, Log, "ShaderCompilingManager state={}: remaining={}, pending={}, workers={}.", SaturationState, RemainingJobs, PendingJobs, LocalWorkers);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

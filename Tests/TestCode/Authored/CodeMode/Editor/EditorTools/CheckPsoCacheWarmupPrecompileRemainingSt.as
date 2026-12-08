/**
 * @version v1
 * @summary Queries FShaderPipelineCache precompile backlog, cached PSO totals, and missed-PSO hitch counters for release warm-up verification.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-pso-cache-warmup-precompile-remaining-st
 */
/**
 * @begin check-pso-cache-warmup-precompile-remaining-st
 * @summary Reads live FShaderPipelineCache warm-up metrics and flags remaining precompile queues or runtime PSO cache misses.
 * @topic CodeMode
 */
FShaderPipelineCacheStats Stats;
ShaderPipelineCache::GetStats(Stats);

float32 CoverageRatio = 1.0f;
int32 TotalObserved = Stats.TotalPSOsCached + Stats.MissedPSOs;
if (TotalObserved > 0)
{
	CoverageRatio = float32(Stats.TotalPSOsCached) / float32(TotalObserved);
}

FJsonArray Alerts;
if (Stats.NumPrecompilesRemaining > 0)
{
	Alerts.AddString(FString::Format("{} PSOs are still pending precompilation.", Stats.NumPrecompilesRemaining));
}
if (Stats.MissedPSOs > 10)
{
	Alerts.AddString(FString::Format("Detected {} uncached PSO misses during warm-up soak.", Stats.MissedPSOs));
}
if (Stats.HitchCount > 0)
{
	Alerts.AddString(FString::Format("Observed {} PSO compilation hitches exceeding frame budget.", Stats.HitchCount));
}
if (CoverageRatio < 0.98f)
{
	Alerts.AddString(FString::Format("PSO cache hit ratio ({}) is below 98% release target.", CoverageRatio));
}

FJsonObject Report;
Report.SetBoolField("warmupComplete", Stats.NumPrecompilesRemaining == 0);
Report.SetBoolField("passed", Alerts.Num() == 0);
Report.SetNumberField("numPrecompilesRemaining", Stats.NumPrecompilesRemaining);
Report.SetNumberField("totalPsosCached", Stats.TotalPSOsCached);
Report.SetNumberField("missedPsos", Stats.MissedPSOs);
Report.SetNumberField("hitchCount", Stats.HitchCount);
Report.SetNumberField("coverageRatio", CoverageRatio);
Report.SetArrayField("alerts", Alerts);

UE_LOGFMT(LogAngelscript, Log, "Audited PSO warm-up stats: {} cached, {} missed, {} remaining.", Stats.TotalPSOsCached, Stats.MissedPSOs, Stats.NumPrecompilesRemaining);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

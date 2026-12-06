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
	Alerts.AddString(f"{Stats.NumPrecompilesRemaining} PSOs are still pending precompilation.");
}
if (Stats.MissedPSOs > 10)
{
	Alerts.AddString(f"Detected {Stats.MissedPSOs} uncached PSO misses during warm-up soak.");
}
if (Stats.HitchCount > 0)
{
	Alerts.AddString(f"Observed {Stats.HitchCount} PSO compilation hitches exceeding frame budget.");
}
if (CoverageRatio < 0.98f)
{
	Alerts.AddString(f"PSO cache hit ratio ({CoverageRatio}) is below 98% release target.");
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

Log(f"Audited PSO warm-up stats: {Stats.TotalPSOsCached} cached, {Stats.MissedPSOs} missed, {Stats.NumPrecompilesRemaining} remaining.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

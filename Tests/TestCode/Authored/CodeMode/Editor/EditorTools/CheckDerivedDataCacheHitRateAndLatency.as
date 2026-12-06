/**
 * @version v1
 * @summary Audits Derived Data Cache hit ratios, shared cache latency, and total fetched megabytes to diagnose slow asset loading and shader stalls.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-derived-data-cache-hit-rate-and-latency
 */
/**
 * @begin check-derived-data-cache-hit-rate-and-latency
 * @summary Reads FDerivedDataCacheInterface telemetry counters and flags low hit rates or degraded shared-cache read latency.
 * @topic CodeMode
 */
FDdcSummaryStats Stats;
if (!DerivedDataCache::GetSummaryStats(Stats))
{
	Throw("DerivedDataCache interface is unavailable in the current editor process.");
}

int64 TotalRequests = Stats.GetHits + Stats.GetMisses;
float32 HitRatePercent = TotalRequests > 0 ? (float32(Stats.GetHits) * 100.0f) / float32(TotalRequests) : 100.0f;
float32 SharedGetMb = float32(Stats.SharedGetBytes) / (1024.0f * 1024.0f);
float32 LocalGetMb = float32(Stats.LocalGetBytes) / (1024.0f * 1024.0f);

FJsonArray Warnings;
if (TotalRequests >= 100 && HitRatePercent < 65.0f)
{
	Warnings.AddString(f"DDC hit rate is degraded ({HitRatePercent}%); verify shared DDC mount and DerivedDataBackendGraph.");
	Warning(f"Low DDC hit rate detected: {HitRatePercent}% across {TotalRequests} gets.");
}
if (Stats.AverageSharedGetMs > 40.0f)
{
	Warnings.AddString(f"Shared DDC average get latency is elevated ({Stats.AverageSharedGetMs} ms).");
	Warning(f"Elevated shared DDC latency: {Stats.AverageSharedGetMs} ms.");
}

FJsonObject Report;
Report.SetNumberField("getHits", float64(Stats.GetHits));
Report.SetNumberField("getMisses", float64(Stats.GetMisses));
Report.SetNumberField("hitRatePercent", HitRatePercent);
Report.SetNumberField("localGetMb", LocalGetMb);
Report.SetNumberField("sharedGetMb", SharedGetMb);
Report.SetNumberField("averageSharedGetMs", Stats.AverageSharedGetMs);
Report.SetArrayField("warnings", Warnings);

Log(f"DDC audit: hitRate={HitRatePercent}%, local={LocalGetMb} MB, shared={SharedGetMb} MB, sharedAvg={Stats.AverageSharedGetMs} ms.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

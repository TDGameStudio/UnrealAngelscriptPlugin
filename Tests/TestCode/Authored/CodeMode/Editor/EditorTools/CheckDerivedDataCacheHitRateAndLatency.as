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
	Warnings.AddString(FString::Format("DDC hit rate is degraded ({}%); verify shared DDC mount and DerivedDataBackendGraph.", HitRatePercent));
	UE_LOGFMT(LogAngelscript, Warning, "Low DDC hit rate detected: {}% across {} gets.", HitRatePercent, TotalRequests);
}
if (Stats.AverageSharedGetMs > 40.0f)
{
	Warnings.AddString(FString::Format("Shared DDC average get latency is elevated ({} ms).", Stats.AverageSharedGetMs));
	UE_LOGFMT(LogAngelscript, Warning, "Elevated shared DDC latency: {} ms.", Stats.AverageSharedGetMs);
}

FJsonObject Report;
Report.SetNumberField("getHits", float64(Stats.GetHits));
Report.SetNumberField("getMisses", float64(Stats.GetMisses));
Report.SetNumberField("hitRatePercent", HitRatePercent);
Report.SetNumberField("localGetMb", LocalGetMb);
Report.SetNumberField("sharedGetMb", SharedGetMb);
Report.SetNumberField("averageSharedGetMs", Stats.AverageSharedGetMs);
Report.SetArrayField("warnings", Warnings);

UE_LOGFMT(LogAngelscript, Log, "DDC audit: hitRate={}%, local={} MB, shared={} MB, sharedAvg={} ms.", HitRatePercent, LocalGetMb, SharedGetMb, Stats.AverageSharedGetMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

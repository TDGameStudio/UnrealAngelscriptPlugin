/**
 * @version v1
 * @summary Detect Nanite streaming pool saturation, cluster page faults, and root page allocation pressure at runtime.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-nanite-pool-page-faults
 */
/**
 * @begin check-nanite-pool-page-faults
 * @summary Reads Nanite::FStreamingManager residency metrics to identify cluster page thrashing, root page exhaustion, and I/O queue stalls.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Nanite streaming pool diagnostics.");
}

auto PoolStats = NaniteDebug::GetStreamingPoolStats();
float64 PoolUtilPct = PoolStats.MaxStreamingPoolMB > 0.01
	? (PoolStats.AllocatedStreamingMB / PoolStats.MaxStreamingPoolMB) * 100.0
	: 0.0;
float64 RootPageUtilPct = PoolStats.MaxRootPages > 0
	? (float64(PoolStats.AllocatedRootPages) / float64(PoolStats.MaxRootPages)) * 100.0
	: 0.0;

bool bPoolThrashing = PoolStats.PageFaultsThisFrame > 128 || PoolStats.EvictedPagesThisFrame > 64;
bool bRootPageRisk = RootPageUtilPct > 85.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("maxStreamingPoolMB", PoolStats.MaxStreamingPoolMB);
Report.SetNumberField("allocatedStreamingMB", PoolStats.AllocatedStreamingMB);
Report.SetNumberField("poolUtilizationPct", PoolUtilPct);
Report.SetNumberField("allocatedRootPages", PoolStats.AllocatedRootPages);
Report.SetNumberField("maxRootPages", PoolStats.MaxRootPages);
Report.SetNumberField("rootPageUtilizationPct", RootPageUtilPct);
Report.SetNumberField("pageFaultsThisFrame", PoolStats.PageFaultsThisFrame);
Report.SetNumberField("evictedPagesThisFrame", PoolStats.EvictedPagesThisFrame);
Report.SetNumberField("pendingAsyncIoRequests", PoolStats.PendingAsyncIoRequests);
Report.SetBoolField("poolThrashingDetected", bPoolThrashing);
Report.SetBoolField("rootPageExhaustionRisk", bRootPageRisk);

if (bPoolThrashing || bRootPageRisk)
{
	UE_LOGFMT(LogAngelscript, Warning, "Nanite streaming pressure: pool={}%, rootPages={}%, faults={}.", PoolUtilPct, RootPageUtilPct, PoolStats.PageFaultsThisFrame);
}
UE_LOGFMT(LogAngelscript, Log, "Nanite streaming pool: {}/{} MB ({}%), {} pending I/O.", PoolStats.AllocatedStreamingMB, PoolStats.MaxStreamingPoolMB, PoolUtilPct, PoolStats.PendingAsyncIoRequests);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

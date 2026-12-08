/**
 * @version v1
 * @summary Monitor Lumen Surface Cache physical atlas utilization, card page evictions, and unallocated card deficits.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * monitor-lumen-surface-cache-atlas-utilization
 */
/**
 * @begin monitor-lumen-surface-cache-atlas-utilization
 * @summary Queries LumenDebug surface cache metrics to detect physical atlas pressure, high page eviction churn, and dark uncached meshes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Lumen surface cache monitoring.");
}

auto CacheStats = LumenDebug::GetSurfaceCacheStats(World);
float64 AtlasUtilPct = CacheStats.TotalPhysicalPages > 0
	? (float64(CacheStats.AllocatedPhysicalPages) / float64(CacheStats.TotalPhysicalPages)) * 100.0
	: 0.0;
float64 DeficientCardPct = CacheStats.TotalMeshCards > 0
	? (float64(CacheStats.UnallocatedMeshCards) / float64(CacheStats.TotalMeshCards)) * 100.0
	: 0.0;

bool bAtlasSaturated = AtlasUtilPct > 92.0 || CacheStats.UnallocatedMeshCards > 32;
bool bHighChurn = CacheStats.EvictedPagesPerFrame > 48 || CacheStats.CapturedCardsPerFrame > 128;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("allocatedPhysicalPages", CacheStats.AllocatedPhysicalPages);
Report.SetNumberField("totalPhysicalPages", CacheStats.TotalPhysicalPages);
Report.SetNumberField("atlasUtilizationPct", AtlasUtilPct);
Report.SetNumberField("totalMeshCards", CacheStats.TotalMeshCards);
Report.SetNumberField("unallocatedMeshCards", CacheStats.UnallocatedMeshCards);
Report.SetNumberField("deficientCardPct", DeficientCardPct);
Report.SetNumberField("evictedPagesPerFrame", CacheStats.EvictedPagesPerFrame);
Report.SetNumberField("capturedCardsPerFrame", CacheStats.CapturedCardsPerFrame);
Report.SetNumberField("surfaceCacheVramMB", CacheStats.AtlasMemoryMB);
Report.SetBoolField("atlasSaturated", bAtlasSaturated);
Report.SetBoolField("highEvictionChurn", bHighChurn);

if (bAtlasSaturated || bHighChurn)
{
	UE_LOGFMT(LogAngelscript, Warning, "Lumen surface cache alert: atlas={}%, unallocatedCards={}, evicted={}/frame.", AtlasUtilPct, CacheStats.UnallocatedMeshCards, CacheStats.EvictedPagesPerFrame);
}
UE_LOGFMT(LogAngelscript, Log, "Lumen surface cache: {}% full ({} MB), {} captures/frame.", AtlasUtilPct, CacheStats.AtlasMemoryMB, CacheStats.CapturedCardsPerFrame);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

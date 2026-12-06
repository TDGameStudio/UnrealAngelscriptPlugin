/**
 * @version v1
 * @summary Audit Virtual Shadow Map physical page pool utilization, page overflow counts, and clipmap vs local light page share.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-vsm-physical-page-pool-usage
 */
/**
 * @begin check-vsm-physical-page-pool-usage
 * @summary Queries FVirtualShadowMapArray page pool counters via VSMDebug to detect physical page exhaustion and shadow clipping artifacts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for VSM physical page pool audit.");
}

auto PoolStats = VSMDebug::GetPagePoolStats(World);
int32 MaxPhysicalPages = Console::FindCVar("r.Shadow.Virtual.MaxPhysicalPages").GetInt();
int32 EffectivePoolCap = MaxPhysicalPages > 0 ? MaxPhysicalPages : PoolStats.MaxPhysicalPages;

float64 PoolUtilPct = EffectivePoolCap > 0
	? (float64(PoolStats.AllocatedPhysicalPages) / float64(EffectivePoolCap)) * 100.0
	: 0.0;
float64 StaticCachedPct = PoolStats.AllocatedPhysicalPages > 0
	? (float64(PoolStats.StaticCachedPages) / float64(PoolStats.AllocatedPhysicalPages)) * 100.0
	: 0.0;

bool bPoolExhausted = PoolStats.OverflowPageCount > 0 || PoolUtilPct > 92.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("maxPhysicalPages", EffectivePoolCap);
Report.SetNumberField("allocatedPhysicalPages", PoolStats.AllocatedPhysicalPages);
Report.SetNumberField("poolUtilizationPct", PoolUtilPct);
Report.SetNumberField("overflowPageCount", PoolStats.OverflowPageCount);
Report.SetNumberField("directionalClipmapPages", PoolStats.DirectionalClipmapPages);
Report.SetNumberField("localLightPages", PoolStats.LocalLightPages);
Report.SetNumberField("staticCachedPages", PoolStats.StaticCachedPages);
Report.SetNumberField("staticCachedPct", StaticCachedPct);
Report.SetNumberField("physicalPoolVramMB", PoolStats.PhysicalPoolMemoryMB);
Report.SetBoolField("poolExhaustionDetected", bPoolExhausted);

if (bPoolExhausted)
{
	Warning(f"VSM physical page pool exhaustion: {PoolStats.AllocatedPhysicalPages}/{EffectivePoolCap} ({PoolUtilPct}%), overflow={PoolStats.OverflowPageCount}.");
}
Log(f"VSM page pool: {PoolUtilPct}% used ({PoolStats.DirectionalClipmapPages} clipmap, {PoolStats.LocalLightPages} local), {PoolStats.PhysicalPoolMemoryMB} MB.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

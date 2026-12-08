/**
 * @version v1
 * @summary Audit runtime Texture Streaming pool wanted versus resident VRAM budgets via IStreamingManager telemetry.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:TexturePixelInspect
 *
 * check-texture-wanted-vs-resident-mips
 */
/**
 * @begin check-texture-wanted-vs-resident-mips
 * @summary Queries IStreamingManager texture pool counters to quantify over-budget wanted MB, dropped mip pressure, and non-streaming overhead.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for texture streaming pool audit.");
}

auto Pool = StreamingDebug::GetTexturePoolStats();
float64 OverBudgetMB = Pool.WantedMemoryMB - Pool.PoolBudgetMB;
if (OverBudgetMB < 0.0)
{
	OverBudgetMB = 0.0;
}
float64 ResidentPct = Pool.PoolBudgetMB > 0.01 ? (Pool.AllocatedMemoryMB / Pool.PoolBudgetMB) * 100.0 : 0.0;
float64 NonStreamingSharePct = Pool.PoolBudgetMB > 0.01 ? (Pool.NonStreamingMemoryMB / Pool.PoolBudgetMB) * 100.0 : 0.0;

bool bPoolOverBudget = Pool.WantedMemoryMB > Pool.PoolBudgetMB;
bool bNonStreamingHeavy = NonStreamingSharePct > 35.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("poolBudgetMB", Pool.PoolBudgetMB);
Report.SetNumberField("wantedMemoryMB", Pool.WantedMemoryMB);
Report.SetNumberField("allocatedMemoryMB", Pool.AllocatedMemoryMB);
Report.SetNumberField("overBudgetMB", OverBudgetMB);
Report.SetNumberField("nonStreamingMemoryMB", Pool.NonStreamingMemoryMB);
Report.SetNumberField("residentUtilizationPct", ResidentPct);
Report.SetNumberField("nonStreamingSharePct", NonStreamingSharePct);
Report.SetNumberField("texturesWithDroppedMips", Pool.DroppedMipTextureCount);
Report.SetNumberField("pendingStreamInRequests", Pool.PendingStreamInCount);
Report.SetBoolField("poolOverBudget", bPoolOverBudget);
Report.SetBoolField("nonStreamingShareHigh", bNonStreamingHeavy);

if (bPoolOverBudget)
{
	UE_LOGFMT(LogAngelscript, Warning, "Texture streaming pool over budget by {} MB (wanted={} MB, budget={} MB, droppedMips={}).", OverBudgetMB, Pool.WantedMemoryMB, Pool.PoolBudgetMB, Pool.DroppedMipTextureCount);
}
UE_LOGFMT(LogAngelscript, Log, "Texture streaming pool: {}/{} MB ({}%), non-streaming={} MB.", Pool.AllocatedMemoryMB, Pool.PoolBudgetMB, ResidentPct, Pool.NonStreamingMemoryMB);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

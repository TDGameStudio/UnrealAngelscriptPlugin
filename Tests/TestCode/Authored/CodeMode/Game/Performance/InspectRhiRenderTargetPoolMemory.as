/**
 * @version v1
 * @summary Audit RHI RenderTarget pool VRAM footprint, stale unused render targets, and largest RDG transient allocations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-rhi-render-target-pool-memory
 */
/**
 * @begin inspect-rhi-render-target-pool-memory
 * @summary Inspects GRenderTargetPool entries via RHIDebug to detect leaked or stale pooled render targets and transient VRAM spikes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for RHI RenderTarget pool audit.");
}

auto PoolStats = RHIDebug::GetRenderTargetPoolStats();
int32 StaleTargetCount = 0;
float64 StaleMemoryMB = 0.0;
FJsonArray LargestTargets;

for (int32 Idx = 0; Idx < PoolStats.Entries.Num(); ++Idx)
{
	auto Entry = PoolStats.Entries[Idx];
	if (Entry.UnusedFrames >= 30)
	{
		StaleTargetCount += 1;
		StaleMemoryMB += Entry.MemoryMB;
	}

	if (Entry.MemoryMB >= 8.0 && LargestTargets.Num() < 25)
	{
		FJsonObject Item;
		Item.SetStringField("debugName", Entry.DebugName);
		Item.SetStringField("pixelFormat", Entry.PixelFormat);
		Item.SetNumberField("width", Entry.Width);
		Item.SetNumberField("height", Entry.Height);
		Item.SetNumberField("memoryMB", Entry.MemoryMB);
		Item.SetNumberField("unusedFrames", Entry.UnusedFrames);
		Item.SetBoolField("isTransientRdg", Entry.bIsTransientRdg);
		LargestTargets.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("pooledTargetCount", PoolStats.Entries.Num());
Report.SetNumberField("totalPoolMemoryMB", PoolStats.TotalAllocatedMB);
Report.SetNumberField("transientRdgMemoryMB", PoolStats.TransientRdgMemoryMB);
Report.SetNumberField("staleTargetCount", StaleTargetCount);
Report.SetNumberField("staleTargetMemoryMB", StaleMemoryMB);
Report.SetArrayField("largestTargets", LargestTargets);

if (StaleMemoryMB > 64.0)
{
	UE_LOGFMT(LogAngelscript, Warning, "RHI RenderTarget pool holds {} MB across {} stale targets unused for >=30 frames.", StaleMemoryMB, StaleTargetCount);
}
UE_LOGFMT(LogAngelscript, Log, "RHI RenderTarget pool: {} targets totaling {} MB (RDG transient={} MB).", PoolStats.Entries.Num(), PoolStats.TotalAllocatedMB, PoolStats.TransientRdgMemoryMB);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

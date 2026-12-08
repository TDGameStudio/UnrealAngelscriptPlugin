/**
 * @version v1
 * @summary Measure frame synchronization wait and RHI bubble overhead by comparing wall-clock FrameTimeMs against the slowest thread stage.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-gpu-sync-and-rhi-bubble
 */
/**
 * @begin profile-gpu-sync-and-rhi-bubble
 * @summary Calculates unexplained sync/present overhead from PerfDebug::GetFrameTimings to flag VSync stalls, swapchain waits, or RHI bubbles.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GPU sync and RHI bubble overhead audit.");
}

auto Timings = PerfDebug::GetFrameTimings();
float64 MaxStage = Timings.GameThreadMs;
if (Timings.RenderThreadMs > MaxStage)
{
	MaxStage = Timings.RenderThreadMs;
}
if (Timings.RHIThreadMs > MaxStage)
{
	MaxStage = Timings.RHIThreadMs;
}
if (Timings.GPUTimeMs > MaxStage)
{
	MaxStage = Timings.GPUTimeMs;
}

float64 SyncOverheadMs = Timings.FrameTimeMs - MaxStage;
if (SyncOverheadMs < 0.0)
{
	SyncOverheadMs = 0.0;
}

float64 SyncOverheadRatio = Timings.FrameTimeMs > 0.01 ? SyncOverheadMs / Timings.FrameTimeMs : 0.0;
bool bBubbleDetected = SyncOverheadMs >= 2.5 && SyncOverheadRatio >= 0.15;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("frameTimeMs", Timings.FrameTimeMs);
Report.SetNumberField("slowestStageMs", MaxStage);
Report.SetNumberField("syncOrBubbleOverheadMs", SyncOverheadMs);
Report.SetNumberField("syncOverheadRatio", SyncOverheadRatio);
Report.SetBoolField("syncBubbleDetected", bBubbleDetected);

UE_LOGFMT(LogAngelscript, Log, "Sync/RHI bubble audit: Frame={} ms, slowest stage={} ms, sync overhead={} ms.", Timings.FrameTimeMs, MaxStage, SyncOverheadMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

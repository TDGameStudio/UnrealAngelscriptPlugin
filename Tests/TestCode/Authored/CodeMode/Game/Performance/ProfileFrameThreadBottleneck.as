/**
 * @version v1
 * @summary Classify the active runtime frame bottleneck across GameThread, RenderThread, RHIThread, and GPU against a 60 FPS target.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-frame-thread-bottleneck
 */
/**
 * @begin profile-frame-thread-bottleneck
 * @summary Samples PerfDebug::GetFrameTimings, identifies the dominant pipeline stage, and calculates budget headroom relative to 16.67 ms.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for frame thread bottleneck classification.");
}

auto Timings = PerfDebug::GetFrameTimings();
float64 TargetMs = 16.67;

FString Bottleneck = "GameThread";
float64 PeakStageMs = Timings.GameThreadMs;

if (Timings.RenderThreadMs > PeakStageMs)
{
	PeakStageMs = Timings.RenderThreadMs;
	Bottleneck = "RenderThread";
}
if (Timings.RHIThreadMs > PeakStageMs)
{
	PeakStageMs = Timings.RHIThreadMs;
	Bottleneck = "RHIThread";
}
if (Timings.GPUTimeMs > PeakStageMs)
{
	PeakStageMs = Timings.GPUTimeMs;
	Bottleneck = "GPU";
}

float64 HeadroomMs = TargetMs - PeakStageMs;
bool bOverBudget = PeakStageMs > TargetMs;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("dominantBottleneck", Bottleneck);
Report.SetNumberField("frameTimeMs", Timings.FrameTimeMs);
Report.SetNumberField("gameThreadMs", Timings.GameThreadMs);
Report.SetNumberField("renderThreadMs", Timings.RenderThreadMs);
Report.SetNumberField("rhiThreadMs", Timings.RHIThreadMs);
Report.SetNumberField("gpuTimeMs", Timings.GPUTimeMs);
Report.SetNumberField("peakStageMs", PeakStageMs);
Report.SetNumberField("budgetHeadroomMs", HeadroomMs);
Report.SetBoolField("overSixtyFpsBudget", bOverBudget);

UE_LOGFMT(LogAngelscript, Log, "Frame bottleneck: {} ({} ms peak, Frame={} ms, OverBudget={}).", Bottleneck, PeakStageMs, Timings.FrameTimeMs, bOverBudget);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

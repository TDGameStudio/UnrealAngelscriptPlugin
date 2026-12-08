/**
 * @version v1
 * @summary Trigger an Unreal Insights ring-buffer trace snapshot automatically when frame timing exceeds the runtime hitch threshold.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-hitch-insights-trace
 */
/**
 * @begin capture-hitch-insights-trace
 * @summary Checks PerfDebug::GetFrameTimings against a 40 ms hitch threshold and calls TraceAuxiliary::WriteSnapshot when a hitch occurs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for hitch-triggered Insights trace snapshot.");
}

auto Timings = PerfDebug::GetFrameTimings();
float64 HitchThresholdMs = 40.0;
bool bHitchDetected = Timings.FrameTimeMs >= HitchThresholdMs;
bool bSnapshotWritten = false;
FString SnapshotPath = "Saved/Profiling/CodeMode_HitchSnapshot.utrace";

if (bHitchDetected)
{
	TraceAuxiliary::EmitBookmark("CodeMode_HitchDetected");
	bSnapshotWritten = TraceAuxiliary::WriteSnapshot(SnapshotPath);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("frameTimeMs", Timings.FrameTimeMs);
Report.SetNumberField("gameThreadMs", Timings.GameThreadMs);
Report.SetNumberField("renderThreadMs", Timings.RenderThreadMs);
Report.SetNumberField("gpuTimeMs", Timings.GPUTimeMs);
Report.SetNumberField("hitchThresholdMs", HitchThresholdMs);
Report.SetBoolField("hitchDetected", bHitchDetected);
Report.SetBoolField("snapshotWritten", bSnapshotWritten);
Report.SetStringField("snapshotPath", bSnapshotWritten ? SnapshotPath : "None");

if (bHitchDetected)
{
	UE_LOGFMT(LogAngelscript, Warning, "Hitch detected ({} ms >= {} ms); Insights snapshot written={}.", Timings.FrameTimeMs, HitchThresholdMs, bSnapshotWritten);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No hitch detected ({} ms < {} ms); Insights snapshot skipped.", Timings.FrameTimeMs, HitchThresholdMs);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

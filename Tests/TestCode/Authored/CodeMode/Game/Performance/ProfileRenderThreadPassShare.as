/**
 * @version v1
 * @summary Break down GPU frame time across BasePass, ShadowDepths, Lumen, Translucency, and PostProcessing passes to flag top GPU consumers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-render-thread-pass-share
 */
/**
 * @begin profile-render-thread-pass-share
 * @summary Queries PerfDebug::GetGpuPassTimings, computes each pass's percentage of total GPU time, and flags passes exceeding 3.0 ms.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GPU pass timing breakdown.");
}

auto Timings = PerfDebug::GetFrameTimings();
auto GpuPasses = PerfDebug::GetGpuPassTimings();

float64 TotalGpuMs = Timings.GPUTimeMs > 0.01 ? Timings.GPUTimeMs : 0.01;
FString HottestPass = "None";
float64 HottestPassMs = 0.0;
FJsonArray OverThreeMsPasses;

for (int32 Idx = 0; Idx < GpuPasses.Num(); ++Idx)
{
	auto Pass = GpuPasses[Idx];
	if (Pass.DurationMs > HottestPassMs)
	{
		HottestPassMs = Pass.DurationMs;
		HottestPass = Pass.PassName;
	}

	if (Pass.DurationMs >= 3.0)
	{
		FJsonObject Item;
		Item.SetStringField("passName", Pass.PassName);
		Item.SetNumberField("durationMs", Pass.DurationMs);
		Item.SetNumberField("gpuSharePct", (Pass.DurationMs / TotalGpuMs) * 100.0);
		Item.SetNumberField("drawCalls", Pass.DrawCalls);
		OverThreeMsPasses.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalGpuMs", Timings.GPUTimeMs);
Report.SetNumberField("sampledPassCount", GpuPasses.Num());
Report.SetStringField("hottestPassName", HottestPass);
Report.SetNumberField("hottestPassMs", HottestPassMs);
Report.SetNumberField("heavyPassCount", OverThreeMsPasses.Num());
Report.SetArrayField("heavyPasses", OverThreeMsPasses);

UE_LOGFMT(LogAngelscript, Log, "GPU pass breakdown: total={} ms, hottest={} ({} ms), {} passes >= 3.0 ms.", Timings.GPUTimeMs, HottestPass, HottestPassMs, OverThreeMsPasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

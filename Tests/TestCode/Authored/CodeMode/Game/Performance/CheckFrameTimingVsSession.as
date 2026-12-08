/**
 * @version v1
 * @summary Detect multi-thread frame timing regressions by comparing current GameThread, RenderThread, RHIThread, and GPU times against session baselines.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeDeepDebug
 *
 * check-frame-timing-vs-session
 */
/**
 * @begin check-frame-timing-vs-session
 * @summary Persists or compares PerfDebug::GetFrameTimings metrics in CodeMode session storage and flags any pipeline stage regressing over 15 percent.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for multi-thread frame timing regression detection.");
}

auto Current = PerfDebug::GetFrameTimings();
bool bHasBaseline = CodeMode::SessionHas("PerfBaseline.GameThreadMs");

float64 BaseGT = bHasBaseline ? String::Conv_StringToFloat(CodeMode::SessionGet("PerfBaseline.GameThreadMs")) : Current.GameThreadMs;
float64 BaseRT = bHasBaseline ? String::Conv_StringToFloat(CodeMode::SessionGet("PerfBaseline.RenderThreadMs")) : Current.RenderThreadMs;
float64 BaseRHI = bHasBaseline ? String::Conv_StringToFloat(CodeMode::SessionGet("PerfBaseline.RHIThreadMs")) : Current.RHIThreadMs;
float64 BaseGPU = bHasBaseline ? String::Conv_StringToFloat(CodeMode::SessionGet("PerfBaseline.GPUTimeMs")) : Current.GPUTimeMs;

if (!bHasBaseline)
{
	CodeMode::SessionSet("PerfBaseline.GameThreadMs", FString::Format("{}", Current.GameThreadMs));
	CodeMode::SessionSet("PerfBaseline.RenderThreadMs", FString::Format("{}", Current.RenderThreadMs));
	CodeMode::SessionSet("PerfBaseline.RHIThreadMs", FString::Format("{}", Current.RHIThreadMs));
	CodeMode::SessionSet("PerfBaseline.GPUTimeMs", FString::Format("{}", Current.GPUTimeMs));
}

float64 GtPct = BaseGT > 0.01 ? ((Current.GameThreadMs - BaseGT) / BaseGT) * 100.0 : 0.0;
float64 RtPct = BaseRT > 0.01 ? ((Current.RenderThreadMs - BaseRT) / BaseRT) * 100.0 : 0.0;
float64 RhiPct = BaseRHI > 0.01 ? ((Current.RHIThreadMs - BaseRHI) / BaseRHI) * 100.0 : 0.0;
float64 GpuPct = BaseGPU > 0.01 ? ((Current.GPUTimeMs - BaseGPU) / BaseGPU) * 100.0 : 0.0;

FJsonArray RegressedStages;
if (GtPct > 15.0)
{
	RegressedStages.AddString("GameThread");
}
if (RtPct > 15.0)
{
	RegressedStages.AddString("RenderThread");
}
if (RhiPct > 15.0)
{
	RegressedStages.AddString("RHIThread");
}
if (GpuPct > 15.0)
{
	RegressedStages.AddString("GPU");
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("comparedAgainstBaseline", bHasBaseline);
Report.SetNumberField("gameThreadDeltaPct", GtPct);
Report.SetNumberField("renderThreadDeltaPct", RtPct);
Report.SetNumberField("rhiThreadDeltaPct", RhiPct);
Report.SetNumberField("gpuDeltaPct", GpuPct);
Report.SetNumberField("regressedStageCount", RegressedStages.Num());
Report.SetArrayField("regressedStages", RegressedStages);

UE_LOGFMT(LogAngelscript, Log, "Frame regression check: GT {}%, RT {}%, RHI {}%, GPU {}% ({} regressions).", GtPct, RtPct, RhiPct, GpuPct, RegressedStages.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

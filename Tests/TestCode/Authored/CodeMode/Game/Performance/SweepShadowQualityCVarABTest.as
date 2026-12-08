/**
 * @version v1
 * @summary Run a reversible shadow quality CVar A/B sweep while sampling frame timings to measure GPU and RenderThread savings.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeDeepDebug
 *
 * sweep-shadow-quality-c-var-ab-test
 */
/**
 * @begin sweep-shadow-quality-c-var-ab-test
 * @summary Samples PerfDebug::GetFrameTimings across baseline and low sg.ShadowQuality levels, restores the original value, and emits timing deltas.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for shadow quality CVar A/B sweep.");
}

auto ShadowCVar = Console::FindCVar("sg.ShadowQuality");
if (ShadowCVar == nullptr)
{
	Throw("Console variable sg.ShadowQuality could not be resolved.");
}

int32 OriginalQuality = ShadowCVar.GetInt();
auto Baseline = PerfDebug::GetFrameTimings();

int32 TestQuality = OriginalQuality > 1 ? 1 : 3;
ShadowCVar.SetInt(TestQuality);
auto Variant = PerfDebug::GetFrameTimings();

ShadowCVar.SetInt(OriginalQuality);

float64 GpuDeltaMs = Variant.GPUTimeMs - Baseline.GPUTimeMs;
float64 RenderDeltaMs = Variant.RenderThreadMs - Baseline.RenderThreadMs;
int32 DrawCallDelta = Variant.DrawCalls - Baseline.DrawCalls;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("cvar", "sg.ShadowQuality");
Report.SetNumberField("originalValue", OriginalQuality);
Report.SetNumberField("testedValue", TestQuality);
Report.SetNumberField("baselineGpuMs", Baseline.GPUTimeMs);
Report.SetNumberField("variantGpuMs", Variant.GPUTimeMs);
Report.SetNumberField("gpuDeltaMs", GpuDeltaMs);
Report.SetNumberField("renderThreadDeltaMs", RenderDeltaMs);
Report.SetNumberField("drawCallDelta", DrawCallDelta);

UE_LOGFMT(LogAngelscript, Log, "ShadowQuality A/B ({} to {}): GPU delta {} ms, RenderThread delta {} ms, DrawCalls delta {}.", OriginalQuality, TestQuality, GpuDeltaMs, RenderDeltaMs, DrawCallDelta);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

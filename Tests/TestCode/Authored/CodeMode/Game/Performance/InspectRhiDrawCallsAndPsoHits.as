/**
 * @version v1
 * @summary Audit live RHI draw-call counts, rendered triangles, dynamic mesh draw commands, and PSO precache miss hitches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-rhi-draw-calls-and-pso-hits
 */
/**
 * @begin inspect-rhi-draw-calls-and-pso-hits
 * @summary Queries RHIDebug frame draw counters and PSO precache telemetry to flag draw-call spikes and runtime shader compilation stutters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for RHI draw-call and PSO cache audit.");
}

auto DrawStats = RHIDebug::GetFrameDrawStats();
int32 DrawCallBudget = 3000;
float64 DrawBudgetPct = (float64(DrawStats.TotalDrawCalls) / float64(DrawCallBudget)) * 100.0;
float64 PsoMissRatePct = DrawStats.TotalPsoLookups > 0
	? (float64(DrawStats.PsoPrecacheMisses) / float64(DrawStats.TotalPsoLookups)) * 100.0
	: 0.0;

bool bDrawCallSpike = DrawStats.TotalDrawCalls > DrawCallBudget;
bool bPsoHitchRisk = DrawStats.PsoPrecacheMisses > 0 || DrawStats.ActiveAsyncPsoCompiles > 16;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalDrawCalls", DrawStats.TotalDrawCalls);
Report.SetNumberField("drawCallBudget", DrawCallBudget);
Report.SetNumberField("drawCallBudgetPct", DrawBudgetPct);
Report.SetNumberField("primitivesDrawn", DrawStats.PrimitivesDrawn);
Report.SetNumberField("dynamicMeshDrawCommands", DrawStats.DynamicMeshDrawCommands);
Report.SetNumberField("psoPrecacheMisses", DrawStats.PsoPrecacheMisses);
Report.SetNumberField("psoMissRatePct", PsoMissRatePct);
Report.SetNumberField("activeAsyncPsoCompiles", DrawStats.ActiveAsyncPsoCompiles);
Report.SetNumberField("renderThreadMs", DrawStats.RenderThreadMs);
Report.SetNumberField("rhiThreadMs", DrawStats.RhiThreadMs);
Report.SetBoolField("drawCallBudgetExceeded", bDrawCallSpike);
Report.SetBoolField("psoHitchRiskDetected", bPsoHitchRisk);

if (bDrawCallSpike || bPsoHitchRisk)
{
	UE_LOGFMT(LogAngelscript, Warning, "RHI draw/PSO alert: {} draws ({}%), PSO misses={}, asyncPSO={}.", DrawStats.TotalDrawCalls, DrawBudgetPct, DrawStats.PsoPrecacheMisses, DrawStats.ActiveAsyncPsoCompiles);
}
UE_LOGFMT(LogAngelscript, Log, "RHI frame stats: {} draw calls, {} tris, RT={}ms, RHI={}ms.", DrawStats.TotalDrawCalls, DrawStats.PrimitivesDrawn, DrawStats.RenderThreadMs, DrawStats.RhiThreadMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

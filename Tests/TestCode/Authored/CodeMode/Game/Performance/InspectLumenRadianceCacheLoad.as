/**
 * @version v1
 * @summary Audit Lumen Screen Probe Gather and Radiance Cache clipmap probe budgets and temporal reprojection stability.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-lumen-radiance-cache-load
 */
/**
 * @begin inspect-lumen-radiance-cache-load
 * @summary Collects Lumen Radiance Cache probe allocation and Screen Probe Gather disocclusion rates to detect GI noise and trace overflow.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Lumen Radiance Cache pressure audit.");
}

auto GatherStats = LumenDebug::GetScreenProbeGatherStats(World);
float64 ProbePoolPct = GatherStats.MaxRadianceCacheProbes > 0
	? (float64(GatherStats.AllocatedRadianceCacheProbes) / float64(GatherStats.MaxRadianceCacheProbes)) * 100.0
	: 0.0;
float64 ReprojectionRejectPct = GatherStats.TotalScreenProbes > 0
	? (float64(GatherStats.DisoccludedScreenProbes) / float64(GatherStats.TotalScreenProbes)) * 100.0
	: 0.0;

bool bOverflowDetected = GatherStats.RadianceProbeOverflowCount > 0 || ProbePoolPct > 90.0;
bool bTemporalInstability = ReprojectionRejectPct > 35.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalScreenProbes", GatherStats.TotalScreenProbes);
Report.SetNumberField("disoccludedScreenProbes", GatherStats.DisoccludedScreenProbes);
Report.SetNumberField("reprojectionRejectPct", ReprojectionRejectPct);
Report.SetNumberField("allocatedRadianceCacheProbes", GatherStats.AllocatedRadianceCacheProbes);
Report.SetNumberField("maxRadianceCacheProbes", GatherStats.MaxRadianceCacheProbes);
Report.SetNumberField("radianceCachePoolPct", ProbePoolPct);
Report.SetNumberField("radianceProbeOverflowCount", GatherStats.RadianceProbeOverflowCount);
Report.SetNumberField("screenProbeGatherGpuMs", GatherStats.ScreenProbeGatherGpuMs);
Report.SetBoolField("probeOverflowDetected", bOverflowDetected);
Report.SetBoolField("temporalInstabilityFlag", bTemporalInstability);

UE_LOGFMT(LogAngelscript, Log, "Lumen ScreenProbeGather: pool={}%, reject={}%, GPU={}ms.", ProbePoolPct, ReprojectionRejectPct, GatherStats.ScreenProbeGatherGpuMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Audit mesh and audio streaming manager pool utilization and cache starvation counts via IStreamingManager diagnostics.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-audio-mesh-streaming-health
 */
/**
 * @begin check-audio-mesh-streaming-health
 * @summary Queries mesh and audio streaming stats from StreamingDebug to detect pool saturation, pending I/O queues, and audio cache misses.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for mesh and audio streaming pool health audit.");
}

auto MeshStats = StreamingDebug::GetMeshStreamingStats();
auto AudioStats = StreamingDebug::GetAudioStreamingStats();

float64 MeshUtilPct = MeshStats.PoolBudgetMB > 0.01 ? (MeshStats.AllocatedMemoryMB / MeshStats.PoolBudgetMB) * 100.0 : 0.0;
float64 AudioUtilPct = AudioStats.CacheBudgetMB > 0.01 ? (AudioStats.UsedCacheMB / AudioStats.CacheBudgetMB) * 100.0 : 0.0;
bool bStarvationRisk = MeshUtilPct > 90.0 || AudioUtilPct > 90.0 || AudioStats.CacheMissCount > 0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("meshPoolBudgetMB", MeshStats.PoolBudgetMB);
Report.SetNumberField("meshAllocatedMB", MeshStats.AllocatedMemoryMB);
Report.SetNumberField("meshUtilizationPct", MeshUtilPct);
Report.SetNumberField("meshPendingRequests", MeshStats.PendingStreamInCount);
Report.SetNumberField("audioCacheBudgetMB", AudioStats.CacheBudgetMB);
Report.SetNumberField("audioUsedCacheMB", AudioStats.UsedCacheMB);
Report.SetNumberField("audioUtilizationPct", AudioUtilPct);
Report.SetNumberField("audioCacheMissCount", AudioStats.CacheMissCount);
Report.SetBoolField("starvationRiskDetected", bStarvationRisk);

UE_LOGFMT(LogAngelscript, Log, "Mesh/Audio streaming health: Mesh={}% ({} pending), Audio={}% ({} misses).", MeshUtilPct, MeshStats.PendingStreamInCount, AudioUtilPct, AudioStats.CacheMissCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

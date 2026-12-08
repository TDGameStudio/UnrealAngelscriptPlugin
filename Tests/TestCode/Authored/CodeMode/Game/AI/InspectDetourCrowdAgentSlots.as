/**
 * @version v1
 * @summary Audits Detour UCrowdManager active agent slots, avoidance quality tiers, and velocity-clamped agents via Clang C++ internals.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-detour-crowd-agent-slots
 */
/**
 * @begin inspect-detour-crowd-agent-slots
 * @summary Queries CrowdDebug::GetCrowdStats on the active world UCrowdManager to detect slot exhaustion and stalled crowd agents.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Detour CrowdManager slot audit.");
}

FCrowdManagerDiagnostics Stats = CrowdDebug::GetCrowdStats(World);
float64 UtilizationRatio = Stats.MaxAgents > 0 ? float64(Stats.ActiveAgentCount) / float64(Stats.MaxAgents) : 0.0;

if (UtilizationRatio > 0.85)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detour UCrowdManager utilization is high: {}/{} agents.", Stats.ActiveAgentCount, Stats.MaxAgents);
}

FJsonArray StalledEntries;
for (int32 Index = 0; Index < Stats.ClampedAgentNames.Num(); ++Index)
{
	StalledEntries.AddString(Stats.ClampedAgentNames[Index]);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeAgentCount", Stats.ActiveAgentCount);
Report.SetNumberField("maxAgents", Stats.MaxAgents);
Report.SetNumberField("utilizationRatio", UtilizationRatio);
Report.SetNumberField("avoidanceQualityTier", Stats.AvoidanceQualityTier);
Report.SetNumberField("velocityClampedCount", Stats.ClampedAgentNames.Num());
Report.SetNumberField("lastCrowdTickMs", Stats.LastTickDurationMs);
Report.SetArrayField("velocityClampedAgents", StalledEntries);

UE_LOGFMT(LogAngelscript, Log, "Detour CrowdManager audit: {}/{} active agents, {} velocity-clamped.", Stats.ActiveAgentCount, Stats.MaxAgents, Stats.ClampedAgentNames.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

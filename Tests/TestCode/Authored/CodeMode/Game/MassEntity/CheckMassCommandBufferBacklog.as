/**
 * @version v1
 * @summary Audits deferred FMassCommandBuffer queues in FMassEntityManager to detect structural mutation backlogs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassEntity
 *
 * check-mass-command-buffer-backlog
 */
/**
 * @begin check-mass-command-buffer-backlog
 * @summary Inspects pending deferred spawn, destroy, and archetype-transition commands queued on FMassEntityManager.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass command buffer audit.");
}

UMassEntitySubsystem MassSubsystem = MassDebug::GetEntitySubsystem(World);
if (MassSubsystem == nullptr)
{
	Throw("UMassEntitySubsystem is not available in the current world.");
}

FMassCommandBufferStats Stats = MassDebug::GetCommandBufferStats(MassSubsystem);

const int32 MaxPendingCommands = 1024;
const float32 MaxFlushDurationMs = 2.0f;

bool bBacklogAlert = Stats.PendingCommandCount > MaxPendingCommands;
bool bFlushSpikeAlert = Stats.LastFlushDurationMs > MaxFlushDurationMs;

if (bBacklogAlert)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mass command buffer backlog: {} queued commands exceed limit {}.", Stats.PendingCommandCount, MaxPendingCommands);
}
if (bFlushSpikeAlert)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mass command buffer flush spike: last flush took {} ms.", Stats.LastFlushDurationMs);
}

FJsonObject Report;
Report.SetNumberField("pendingCommandCount", Stats.PendingCommandCount);
Report.SetNumberField("pendingSpawnCommands", Stats.PendingSpawnCount);
Report.SetNumberField("pendingDestroyCommands", Stats.PendingDestroyCount);
Report.SetNumberField("pendingCompositionChanges", Stats.PendingCompositionChangeCount);
Report.SetNumberField("lastFlushDurationMs", Stats.LastFlushDurationMs);
Report.SetNumberField("peakFlushDurationMs", Stats.PeakFlushDurationMs);
Report.SetBoolField("isFlushing", Stats.bIsCurrentlyFlushing);
Report.SetBoolField("backlogAlert", bBacklogAlert);
Report.SetBoolField("flushSpikeAlert", bFlushSpikeAlert);

UE_LOGFMT(LogAngelscript, Log, "Mass command buffer audit: pending={}, lastFlush={} ms.", Stats.PendingCommandCount, Stats.LastFlushDurationMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

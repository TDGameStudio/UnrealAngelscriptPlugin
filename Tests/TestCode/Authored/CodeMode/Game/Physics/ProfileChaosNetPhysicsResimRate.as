/**
 * @version v1
 * @summary Audits Chaos networked physics resimulation frequency, rewind history buffer pressure, and replication correction error.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-chaos-net-physics-resim-rate
 */
/**
 * @begin profile-chaos-net-physics-resim-rate
 * @summary Queries Chaos network physics manager telemetry to detect excessive server-client rewind resimulations and large position snaps.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for networked physics resimulation audit.");
}

FChaosNetworkPhysicsStats NetStats = ChaosDebug::GetNetworkPhysicsStats(World);
bool bHighResimRate = NetStats.ResimulationsPerSecond > 4.0;
bool bLargeCorrection = NetStats.MaxCorrectionDistanceCm > 75.0;

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("replicatedPhysicsActors", NetStats.ReplicatedActorCount);
Report.SetNumberField("resimulationsPerSecond", NetStats.ResimulationsPerSecond);
Report.SetNumberField("avgResimSteps", NetStats.AvgResimulationSteps);
Report.SetNumberField("maxCorrectionDistanceCm", NetStats.MaxCorrectionDistanceCm);
Report.SetNumberField("rewindHistoryFrames", NetStats.RewindHistoryFrames);
Report.SetBoolField("highResimRate", bHighResimRate);
Report.SetBoolField("largeCorrectionDetected", bLargeCorrection);

if (bHighResimRate || bLargeCorrection)
{
	Warning(f"Networked physics instability: {NetStats.ResimulationsPerSecond} resims/sec, max snap {NetStats.MaxCorrectionDistanceCm} cm.");
}
else
{
	Log(f"Networked Chaos physics stable across {NetStats.ReplicatedActorCount} replicated actors.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

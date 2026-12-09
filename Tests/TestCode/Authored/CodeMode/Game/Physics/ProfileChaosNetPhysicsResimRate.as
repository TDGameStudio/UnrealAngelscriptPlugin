/**
 * @summary Audits Chaos networked physics resimulation frequency, rewind history buffer pressure, and replication correction error.
 * @topic CodeMode, GameHost, Game, Physics, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:ChaosPhysics, Cap:RuntimeDeepDebug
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
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("replicatedPhysicsActors", NetStats.ReplicatedActorCount);
Report.SetNumberField("resimulationsPerSecond", NetStats.ResimulationsPerSecond);
Report.SetNumberField("avgResimSteps", NetStats.AvgResimulationSteps);
Report.SetNumberField("maxCorrectionDistanceCm", NetStats.MaxCorrectionDistanceCm);
Report.SetNumberField("rewindHistoryFrames", NetStats.RewindHistoryFrames);
Report.SetBoolField("highResimRate", bHighResimRate);
Report.SetBoolField("largeCorrectionDetected", bLargeCorrection);

if (bHighResimRate || bLargeCorrection)
{
	UE_LOGFMT(LogAngelscript, Warning, "Networked physics instability: {} resims/sec, max snap {} cm.", NetStats.ResimulationsPerSecond, NetStats.MaxCorrectionDistanceCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Networked Chaos physics stable across {} replicated actors.", NetStats.ReplicatedActorCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

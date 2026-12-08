/**
 * @version v1
 * @summary Audit client movement timestamp skew and time-discrepancy accumulators to detect clock drift or speedhack anomalies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-client-move-timestamp-skew-and-drift
 */
/**
 * @begin check-client-move-timestamp-skew-and-drift
 * @summary Inspect FNetworkPredictionData_Server_Character CurrentClientTimeStamp and ServerTimeStampLastServerMove discrepancy bounds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for client move timestamp skew audit.");
}

const float32 MaxHealthyDiscrepancySeconds = 0.25f;
TArray<FClientTimestampDriftStat> DriftStats = NetDebug::GetMovementTimestampDriftStats(World);

int32 PositiveDriftPlayers = 0;
int32 NegativeDriftPlayers = 0;
int32 ResolutionTriggeredCount = 0;
FJsonArray DriftingClients;

for (int32 DIdx = 0; DIdx < DriftStats.Num(); ++DIdx)
{
	FClientTimestampDriftStat Stat = DriftStats[DIdx];
	if (Stat.TimeDiscrepancySeconds > MaxHealthyDiscrepancySeconds)
	{
		PositiveDriftPlayers += 1;
	}
	else if (Stat.TimeDiscrepancySeconds < -MaxHealthyDiscrepancySeconds)
	{
		NegativeDriftPlayers += 1;
	}

	if (Stat.bIsResolvingTimeDiscrepancy)
	{
		ResolutionTriggeredCount += 1;
	}

	if (FMath::Abs(Stat.TimeDiscrepancySeconds) >= MaxHealthyDiscrepancySeconds || Stat.bIsResolvingTimeDiscrepancy)
	{
		FJsonObject Row;
		Row.SetStringField("player", Stat.PlayerName);
		Row.SetNumberField("clientTimestamp", Stat.CurrentClientTimeStamp);
		Row.SetNumberField("serverTimestamp", Stat.ServerTimeStampLastMove);
		Row.SetNumberField("timeDiscrepancySec", Stat.TimeDiscrepancySeconds);
		Row.SetNumberField("lifetimeRawDiscrepancySec", Stat.LifetimeRawDiscrepancySeconds);
		Row.SetBoolField("resolvingDiscrepancy", Stat.bIsResolvingTimeDiscrepancy);
		DriftingClients.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("evaluatedClients", DriftStats.Num());
Report.SetNumberField("positiveFastClockDriftCount", PositiveDriftPlayers);
Report.SetNumberField("negativeSlowClockDriftCount", NegativeDriftPlayers);
Report.SetNumberField("activeDiscrepancyResolutions", ResolutionTriggeredCount);
Report.SetArrayField("driftingClients", DriftingClients);

UE_LOGFMT(LogAngelscript, Log, "Client timestamp skew: {} players checked, {} fast drift, {} slow drift, {} actively resolving.", DriftStats.Num(), PositiveDriftPlayers, NegativeDriftPlayers, ResolutionTriggeredCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

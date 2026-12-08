/**
 * @version v1
 * @summary Audit ELifetimeCondition property replication skip efficiency to identify hot properties missing COND_OwnerOnly or COND_InitialOnly.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-rep-condition-skip-efficiency
 */
/**
 * @begin check-rep-condition-skip-efficiency
 * @summary Query FRepLayout property condition telemetry to measure unconditional sends versus condition-skipped bandwidth savings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for replication condition efficiency audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Active UNetDriver is required to inspect FRepLayout condition stats.");
}

TArray<FRepConditionStat> CondStats = NetDebug::GetRepConditionEfficiencyStats(NetDriver);

int32 UnconditionalHotProps = 0;
int32 TotalSkippedSends = 0;
FJsonArray OptimizationCandidates;

for (int32 CIdx = 0; CIdx < CondStats.Num(); ++CIdx)
{
	FRepConditionStat Stat = CondStats[CIdx];
	TotalSkippedSends += Stat.SkippedByConditionCount;

	bool bIsUnconditional = (Stat.ConditionName == "COND_None");
	if (bIsUnconditional && Stat.SentCount > 100 && Stat.bOnlyReadByOwnerOrInit)
	{
		UnconditionalHotProps += 1;
		FJsonObject Item;
		Item.SetStringField("className", Stat.OwnerClassName);
		Item.SetStringField("propertyName", Stat.PropertyName);
		Item.SetStringField("currentCondition", Stat.ConditionName);
		Item.SetStringField("suggestedCondition", Stat.SuggestedConditionName);
		Item.SetNumberField("sentCount", Stat.SentCount);
		Item.SetNumberField("bytesSent", Stat.TotalBytesSent);
		OptimizationCandidates.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("evaluatedProperties", CondStats.Num());
Report.SetNumberField("totalConditionSkippedSends", TotalSkippedSends);
Report.SetNumberField("unconditionalOptimizationCandidates", UnconditionalHotProps);
Report.SetArrayField("candidates", OptimizationCandidates);

UE_LOGFMT(LogAngelscript, Log, "RepCondition audit: {} properties, {} sends skipped by conditions, {} COND_None optimization candidates.", CondStats.Num(), TotalSkippedSends, UnconditionalHotProps);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

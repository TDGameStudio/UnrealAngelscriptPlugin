/**
 * @version v1
 * @summary Inspects UEnvQueryManager running EQS queries for queue backlogs, frame-budget overruns, or repeated querier timeouts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AI
 * @topic Cap:RuntimeDeepDebug
 *
 * check-aieqs-query-backlog-timeouts
 */
/**
 * @begin check-aieqs-query-backlog-timeouts
 * @summary Audits active UEnvQueryManager instances to catch stalled tactical cover/flanking EQS queries exceeding time slicing budgets or flooding the queue.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for EQS query backlog audit.");
}

const int32 MaxPendingEqsQueries = 24;
const float32 MaxSingleQueryAgeSec = 1.5f;
const float32 MaxQueryExecTimeMs = 4.0f;

TArray<FAIEqsQueryInstanceSnapshot> RunningQueries;
AISquadDebug::GetRunningEqsQueries(World, RunningQueries);

TMap<FString, int32> QueriesPerQuerier;
FJsonArray SlowOrStalled;

for (int32 i = 0; i < RunningQueries.Num(); ++i)
{
	FAIEqsQueryInstanceSnapshot Q = RunningQueries[i];
	int32 Count = QueriesPerQuerier.Contains(Q.QuerierLabel) ? QueriesPerQuerier[Q.QuerierLabel] + 1 : 1;
	QueriesPerQuerier.Add(Q.QuerierLabel, Count);

	bool bTimedOut = (Q.AgeSec > MaxSingleQueryAgeSec);
	bool bHeavyExec = (Q.AccumulatedExecTimeMs > MaxQueryExecTimeMs);
	bool bZeroCandidateItems = (Q.EvaluatedItemCount == 0 && Q.CurrentOptionIndex > 0);

	if (bTimedOut || bHeavyExec || bZeroCandidateItems)
	{
		FJsonObject Entry;
		Entry.SetStringField("queryTemplate", Q.QueryTemplateName);
		Entry.SetStringField("querier", Q.QuerierLabel);
		Entry.SetNumberField("ageSec", Q.AgeSec);
		Entry.SetNumberField("execTimeMs", Q.AccumulatedExecTimeMs);
		Entry.SetNumberField("itemCount", Q.EvaluatedItemCount);
		Entry.SetBoolField("timedOut", bTimedOut);
		Entry.SetBoolField("heavyExec", bHeavyExec);
		SlowOrStalled.AddObject(Entry);
	}
}

FJsonArray FloodedQueriers;
for (auto& __Pair : QueriesPerQuerier)
{
	auto QuerierName = __Pair.Key;
	auto PendingCount = __Pair.Value;
	if (PendingCount >= 3)
	{
		FJsonObject QEntry;
		QEntry.SetStringField("querier", QuerierName);
		QEntry.SetNumberField("pendingQueryCount", PendingCount);
		FloodedQueriers.AddObject(QEntry);
	}
}

bool bQueueOverloaded = (RunningQueries.Num() > MaxPendingEqsQueries);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("runningEqsQueryCount", RunningQueries.Num());
Report.SetBoolField("queueOverloaded", bQueueOverloaded);
Report.SetNumberField("slowOrStalledCount", SlowOrStalled.Num());
Report.SetArrayField("slowOrStalledQueries", SlowOrStalled);
Report.SetArrayField("floodedQueriers", FloodedQueriers);

if (bQueueOverloaded || SlowOrStalled.Num() > 0 || FloodedQueriers.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "EQS backlog audit flagged {} running queries ({} slow/stalled, {} flooded queriers).", RunningQueries.Num(), SlowOrStalled.Num(), FloodedQueriers.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "EQS query backlog audit healthy ({} active queries).", RunningQueries.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

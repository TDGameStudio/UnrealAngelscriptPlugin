/**
 * @version v1
 * @summary Audits UEnvQueryManager active running EQS query counts and flags concurrency spikes saturating the query queue.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQS
 *
 * query-running-eqs-query-counts
 */
/**
 * @begin query-running-eqs-query-counts
 * @summary Inspects UEnvQueryManager RunningQueries queue depth and summarizes active queries by template asset name.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for running EQS query count audit.");
}

UEnvQueryManager EQSManager = EQSDebug::GetQueryManager(World);
if (EQSManager == nullptr)
{
	Throw("UEnvQueryManager is not initialized in the current world.");
}

TArray<FEQSRunningQueryInfo> RunningQueries;
EQSDebug::GetRunningQueries(EQSManager, RunningQueries);

const int32 MaxConcurrentQueries = 24;
TMap<FString, int32> TemplateCounts;

for (int32 Index = 0; Index < RunningQueries.Num(); ++Index)
{
	FString QueryName = RunningQueries[Index].QueryTemplateName;
	int32 Count = 0;
	if (TemplateCounts.Find(QueryName, Count))
	{
		TemplateCounts[QueryName] = Count + 1;
	}
	else
	{
		TemplateCounts.Add(QueryName, 1);
	}
}

bool bQueueOverloaded = RunningQueries.Num() > MaxConcurrentQueries;
if (bQueueOverloaded)
{
	UE_LOGFMT(LogAngelscript, Warning, "UEnvQueryManager has {} concurrent running queries (budget {}).", RunningQueries.Num(), MaxConcurrentQueries);
}

FJsonObject ByTemplate;
for (auto& __Pair : TemplateCounts)
{
	auto TemplateName = __Pair.Key;
	auto Count = __Pair.Value;
	ByTemplate.SetNumberField(TemplateName, Count);
}

FJsonObject Report;
Report.SetNumberField("runningQueryCount", RunningQueries.Num());
Report.SetNumberField("uniqueTemplateCount", TemplateCounts.Num());
Report.SetBoolField("queueOverloaded", bQueueOverloaded);
Report.SetObjectField("queriesByTemplate", ByTemplate);

UE_LOGFMT(LogAngelscript, Log, "EQS running query audit: {} active queries across {} templates.", RunningQueries.Num(), TemplateCounts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

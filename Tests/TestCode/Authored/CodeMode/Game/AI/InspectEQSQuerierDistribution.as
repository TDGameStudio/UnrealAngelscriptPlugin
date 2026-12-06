/**
 * @version v1
 * @summary Inspects UEnvQueryManager active querier distribution to identify AI classes flooding the EQS scheduler.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQS
 *
 * inspect-eqs-querier-distribution
 */
/**
 * @begin inspect-eqs-querier-distribution
 * @summary Groups live EQS requests by querier actor class and flags individual actors holding multiple simultaneous queries.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for EQS querier distribution audit.");
}

UEnvQueryManager EQSManager = EQSDebug::GetQueryManager(World);
if (EQSManager == nullptr)
{
	Throw("UEnvQueryManager is not active in the current world.");
}

TArray<FEQSRunningQueryInfo> RunningQueries;
EQSDebug::GetRunningQueries(EQSManager, RunningQueries);

TMap<FString, int32> ByQuerierClass;
TMap<FString, int32> ByQuerierActor;

for (int32 Index = 0; Index < RunningQueries.Num(); ++Index)
{
	FEQSRunningQueryInfo Query = RunningQueries[Index];

	int32 ClassCount = 0;
	if (ByQuerierClass.Find(Query.QuerierClassName, ClassCount))
	{
		ByQuerierClass[Query.QuerierClassName] = ClassCount + 1;
	}
	else
	{
		ByQuerierClass.Add(Query.QuerierClassName, 1);
	}

	int32 ActorCount = 0;
	if (ByQuerierActor.Find(Query.QuerierActorName, ActorCount))
	{
		ByQuerierActor[Query.QuerierActorName] = ActorCount + 1;
	}
	else
	{
		ByQuerierActor.Add(Query.QuerierActorName, 1);
	}
}

FJsonObject ClassHistogram;
for (auto ClassName, auto Count : ByQuerierClass)
{
	ClassHistogram.SetNumberField(ClassName, Count);
}

FJsonArray MultiQueryActors;
for (auto ActorName, auto ActiveCount : ByQuerierActor)
{
	if (ActiveCount > 2)
	{
		FJsonObject Item;
		Item.SetStringField("querierActor", ActorName);
		Item.SetNumberField("simultaneousQueries", ActiveCount);
		MultiQueryActors.AddObject(Item);
		Warning(f"AI querier {ActorName} has {ActiveCount} simultaneous EQS queries in flight.");
	}
}

FJsonObject Report;
Report.SetNumberField("totalInFlightQueries", RunningQueries.Num());
Report.SetNumberField("uniqueQuerierClasses", ByQuerierClass.Num());
Report.SetNumberField("multiQueryActorCount", MultiQueryActors.Num());
Report.SetObjectField("queriesByClass", ClassHistogram);
Report.SetArrayField("multiQueryActors", MultiQueryActors);

Log(f"EQS querier audit: {RunningQueries.Num()} queries across {ByQuerierClass.Num()} classes, {MultiQueryActors.Num()} actors with >2 active.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Profiles FMassEntityQuery archetype cache rebuilds and empty-query overhead across active Mass processors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassEntity
 *
 * inspect-mass-entity-query-cache-invalidations
 */
/**
 * @begin inspect-mass-entity-query-cache-invalidations
 * @summary Tracks FMassEntityQuery matched archetype counts and cache invalidation frequencies across registered processors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass query cache audit.");
}

UMassSimulationSubsystem SimSubsystem = MassDebug::GetSimulationSubsystem(World);
if (SimSubsystem == nullptr)
{
	Throw("UMassSimulationSubsystem is not available in the current world.");
}

TArray<FMassQueryCacheStats> QueryStats;
MassDebug::GetQueryCacheStats(SimSubsystem, QueryStats);

const int32 HighInvalidationThreshold = 10;
int32 ZeroMatchQueries = 0;
FJsonArray ThrashingQueries;

for (int32 Index = 0; Index < QueryStats.Num(); ++Index)
{
	FMassQueryCacheStats Entry = QueryStats[Index];
	if (Entry.MatchedArchetypeCount == 0)
	{
		ZeroMatchQueries += 1;
	}

	if (Entry.CacheRebuildCountLastSecond > HighInvalidationThreshold)
	{
		FJsonObject Item;
		Item.SetStringField("ownerProcessor", Entry.OwnerProcessorName);
		Item.SetNumberField("matchedArchetypes", Entry.MatchedArchetypeCount);
		Item.SetNumberField("rebuildsLastSecond", Entry.CacheRebuildCountLastSecond);
		Item.SetNumberField("requirementCount", Entry.RequirementCount);
		ThrashingQueries.AddObject(Item);
		Warning(f"Mass query in {Entry.OwnerProcessorName} rebuilt cache {Entry.CacheRebuildCountLastSecond} times/sec.");
	}
}

FJsonObject Report;
Report.SetNumberField("totalQueries", QueryStats.Num());
Report.SetNumberField("zeroMatchQueries", ZeroMatchQueries);
Report.SetNumberField("thrashingQueryCount", ThrashingQueries.Num());
Report.SetArrayField("thrashingQueries", ThrashingQueries);

Log(f"Mass query cache audit: {QueryStats.Num()} queries, {ZeroMatchQueries} empty, {ThrashingQueries.Num()} thrashing.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

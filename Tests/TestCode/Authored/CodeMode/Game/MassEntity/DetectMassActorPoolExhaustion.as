/**
 * @version v1
 * @summary Detects actor pool exhaustion and leaked active actors in UMassRepresentationSubsystem actor management.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassCrowd
 *
 * detect-mass-actor-pool-exhaustion
 */
/**
 * @begin detect-mass-actor-pool-exhaustion
 * @summary Evaluates pooled vs active crowd actor counts and deferred spawn queue failures per template class.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass actor pool audit.");
}

UMassRepresentationSubsystem RepSubsystem = MassCrowdDebug::GetRepresentationSubsystem(World);
if (RepSubsystem == nullptr)
{
	Throw("UMassRepresentationSubsystem is not active in the current world.");
}

TArray<FMassActorPoolStats> PoolStats;
MassCrowdDebug::GetActorPoolStats(RepSubsystem, PoolStats);

int32 TotalActiveActors = 0;
int32 TotalPooledActors = 0;
FJsonArray ExhaustedPools;

for (int32 Index = 0; Index < PoolStats.Num(); ++Index)
{
	FMassActorPoolStats Pool = PoolStats[Index];
	TotalActiveActors += Pool.ActiveActorCount;
	TotalPooledActors += Pool.AvailablePooledCount;

	int32 TotalCapacity = Pool.ActiveActorCount + Pool.AvailablePooledCount;
	float32 Utilization = TotalCapacity > 0 ? float32(Pool.ActiveActorCount) / float32(TotalCapacity) : 0.0f;

	if (Utilization >= 0.90f || Pool.DeferredSpawnQueueCount > 0 || Pool.StuckOffLODActiveCount > 0)
	{
		FJsonObject Item;
		Item.SetStringField("actorClass", Pool.ActorClassName);
		Item.SetNumberField("activeCount", Pool.ActiveActorCount);
		Item.SetNumberField("availablePooledCount", Pool.AvailablePooledCount);
		Item.SetNumberField("utilization", Utilization);
		Item.SetNumberField("deferredSpawnQueue", Pool.DeferredSpawnQueueCount);
		Item.SetNumberField("stuckOffLODActive", Pool.StuckOffLODActiveCount);
		ExhaustedPools.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Mass actor pool {} near exhaustion: {}/{} active, queued={}.", Pool.ActorClassName, Pool.ActiveActorCount, TotalCapacity, Pool.DeferredSpawnQueueCount);
	}
}

FJsonObject Report;
Report.SetNumberField("poolCount", PoolStats.Num());
Report.SetNumberField("totalActiveActors", TotalActiveActors);
Report.SetNumberField("totalAvailablePooled", TotalPooledActors);
Report.SetNumberField("exhaustedPoolCount", ExhaustedPools.Num());
Report.SetArrayField("exhaustedPools", ExhaustedPools);

UE_LOGFMT(LogAngelscript, Log, "Mass actor pool audit: {} active, {} pooled, {} pools flagged.", TotalActiveActors, TotalPooledActors, ExhaustedPools.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

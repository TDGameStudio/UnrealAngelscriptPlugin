/**
 * @version v1
 * @summary Inspects UGameplayCueManager preallocated cue actor pools for exhaustion, thrashing, or unrecycled actor leaks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GAS
 * @topic Cap:RuntimeDeepDebug
 *
 * check-g-cue-notify-actor-pool-exhaustion
 */
/**
 * @begin check-g-cue-notify-actor-pool-exhaustion
 * @summary Audits UGameplayCueManager recycled pool counts against active instanced AGameplayCueNotify_Actor counts per class to catch pool starvation and unrecycled leaks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GameplayCue actor pool audit.");
}

const int32 MaxActiveWithoutRecycle = 24;
const int32 MinReserveRatioPercent = 10;

TArray<FGASCuePoolClassStats> PoolStats;
GASDebug::GetGameplayCueActorPoolStats(World, PoolStats);

int32 TotalActiveInstanced = 0;
int32 TotalRecycledAvailable = 0;
FJsonArray FlaggedPools;

for (int32 i = 0; i < PoolStats.Num(); ++i)
{
	FGASCuePoolClassStats Stat = PoolStats[i];
	TotalActiveInstanced += Stat.ActiveInstanceCount;
	TotalRecycledAvailable += Stat.RecycledPoolCount;

	int32 TotalClassPool = Stat.ActiveInstanceCount + Stat.RecycledPoolCount;
	int32 ReservePercent = (TotalClassPool > 0) ? int32((float32(Stat.RecycledPoolCount) * 100.0f) / float32(TotalClassPool)) : 100;

	bool bPoolExhausted = (Stat.bUsesRecycling && Stat.ActiveInstanceCount > 0 && Stat.RecycledPoolCount == 0);
	bool bLowReserve = (Stat.bUsesRecycling && TotalClassPool >= 8 && ReservePercent < MinReserveRatioPercent);
	bool bHighNonRecycledSpawn = (!Stat.bUsesRecycling && Stat.ActiveInstanceCount > MaxActiveWithoutRecycle);
	bool bUnfinishedRecycleLeak = (Stat.PendingRecycleCount > 4);

	if (bPoolExhausted || bLowReserve || bHighNonRecycledSpawn || bUnfinishedRecycleLeak)
	{
		FJsonObject Entry;
		Entry.SetStringField("cueClass", Stat.CueActorClassName);
		Entry.SetNumberField("activeCount", Stat.ActiveInstanceCount);
		Entry.SetNumberField("recycledAvailable", Stat.RecycledPoolCount);
		Entry.SetNumberField("pendingRecycle", Stat.PendingRecycleCount);
		Entry.SetBoolField("usesRecycling", Stat.bUsesRecycling);
		Entry.SetBoolField("poolExhausted", bPoolExhausted);
		Entry.SetBoolField("highNonRecycledSpawn", bHighNonRecycledSpawn);
		FlaggedPools.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("cueClassesTracked", PoolStats.Num());
Report.SetNumberField("totalActiveInstancedCues", TotalActiveInstanced);
Report.SetNumberField("totalRecycledAvailable", TotalRecycledAvailable);
Report.SetNumberField("flaggedPoolCount", FlaggedPools.Num());
Report.SetArrayField("flaggedPools", FlaggedPools);

if (FlaggedPools.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GameplayCue pool audit flagged {} cue classes with pool exhaustion or excessive non-recycled spawns.", FlaggedPools.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GameplayCue pool audit healthy across {} cue classes ({} active, {} pooled).", PoolStats.Num(), TotalActiveInstanced, TotalRecycledAvailable);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

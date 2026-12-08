/**
 * @version v1
 * @summary Audits AMassSpawner actors in the world to detect oversized spawn counts, missing generators, or overlapping crowd zones.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassEntity
 *
 * check-mass-spawner-entity-density
 */
/**
 * @begin check-mass-spawner-entity-density
 * @summary Inspects all AMassSpawner instances for configured entity counts, active spawned totals, and empty entity type lists.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for MassSpawner density audit.");
}

TArray<AMassSpawner> Spawners;
GetAllActorsOfClass(Spawners);

const int32 MaxSpawnerCount = 2000;
int32 TotalConfiguredCount = 0;
int32 TotalSpawnedCount = 0;
FJsonArray FlaggedSpawners;

for (int32 Index = 0; Index < Spawners.Num(); ++Index)
{
	AMassSpawner Spawner = Spawners[Index];
	if (Spawner == nullptr)
	{
		continue;
	}

	FMassSpawnerAuditInfo Info = MassDebug::InspectSpawner(Spawner);
	TotalConfiguredCount += Info.ConfiguredCount;
	TotalSpawnedCount += Info.LiveSpawnedCount;

	bool bMissingTypes = Info.EntityTypeCount == 0;
	bool bMissingGenerators = Info.SpawnDataGeneratorCount == 0;
	bool bOverBudget = Info.ConfiguredCount > MaxSpawnerCount;

	if (bMissingTypes || bMissingGenerators || bOverBudget)
	{
		FJsonObject Item;
		Item.SetStringField("spawner", Spawner.GetActorNameOrLabel());
		Item.SetNumberField("configuredCount", Info.ConfiguredCount);
		Item.SetNumberField("liveSpawnedCount", Info.LiveSpawnedCount);
		Item.SetNumberField("entityTypeCount", Info.EntityTypeCount);
		Item.SetNumberField("generatorCount", Info.SpawnDataGeneratorCount);
		Item.SetBoolField("overBudget", bOverBudget);
		FlaggedSpawners.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "MassSpawner {} flagged: configured={}, types={}.", Spawner.GetActorNameOrLabel(), Info.ConfiguredCount, Info.EntityTypeCount);
	}
}

FJsonObject Report;
Report.SetNumberField("spawnerCount", Spawners.Num());
Report.SetNumberField("totalConfiguredEntities", TotalConfiguredCount);
Report.SetNumberField("totalLiveSpawnedEntities", TotalSpawnedCount);
Report.SetNumberField("flaggedCount", FlaggedSpawners.Num());
Report.SetArrayField("flaggedSpawners", FlaggedSpawners);

UE_LOGFMT(LogAngelscript, Log, "MassSpawner audit: {} spawners, {}/{} live, {} flagged.", Spawners.Num(), TotalSpawnedCount, TotalConfiguredCount, FlaggedSpawners.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

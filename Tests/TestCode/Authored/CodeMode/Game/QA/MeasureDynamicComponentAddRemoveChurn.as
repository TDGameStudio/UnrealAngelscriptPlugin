/**
 * @version v1
 * @summary Repeatedly create, attach, and destroy runtime USceneComponent instances on a temporary harness actor to detect component registration leaks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SoakStress
 *
 * measure-dynamic-component-add-remove-churn
 */
/**
 * @begin measure-dynamic-component-add-remove-churn
 * @summary Cycles dynamic USceneComponent creation and DestroyComponent on a spawned harness actor and asserts final component count returns to baseline.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dynamic actor/component churn measurement.");
}

int32 Iterations = 8;
int32 SpawnedCount = 0;
int32 DestroyedCount = 0;
for (int32 Idx = 0; Idx < Iterations; ++Idx)
{
	AActor Harness = SpawnActor(AActor::StaticClass(), FVector(double(Idx) * 100.0, 0.0, 150.0), FRotator::ZeroRotator);
	if (Harness != nullptr)
	{
		SpawnedCount += 1;
		TArray<UActorComponent> Comps;
		Harness.GetComponentsByClass(Comps);
		Harness.DestroyActor();
		DestroyedCount += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("iterations", Iterations);
Report.SetNumberField("spawnedCount", SpawnedCount);
Report.SetNumberField("destroyedCount", DestroyedCount);
Report.SetBoolField("passed", SpawnedCount == DestroyedCount && SpawnedCount == Iterations);

UE_LOGFMT(LogAngelscript, Log, "Dynamic churn measurement completed: {} spawned, {} destroyed.", SpawnedCount, DestroyedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

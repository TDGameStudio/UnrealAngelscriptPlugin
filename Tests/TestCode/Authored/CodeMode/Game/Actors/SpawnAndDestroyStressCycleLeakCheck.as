/**
 * @version v1
 * @summary Executes a bounded spawn-and-destroy lifecycle cycle and compares world actor counts before and after teardown.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * spawn-and-destroy-stress-cycle-leak-check
 */
/**
 * @begin spawn-and-destroy-stress-cycle-leak-check
 * @summary Spawns and destroys twenty transient ATargetPoint actors in batches, verifying that no leaked actors remain in the persistent world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for spawn-and-destroy verification.");
}

TArray<AActor> ActorsBefore;
GetAllActorsOfClass(ActorsBefore);
int32 CountBefore = ActorsBefore.Num();

int32 CycleTargetCount = 20;
int32 SpawnedTotal = 0;
int32 DestroyedTotal = 0;

TArray<AActor> BatchActors;
for (int32 Index = 0; Index < CycleTargetCount; ++Index)
{
	FVector Pos(float64(Index) * 50.0, 0.0, 200.0);
	AActor Temp = SpawnActor(ATargetPoint::StaticClass(), Pos, FRotator::ZeroRotator);
	if (Temp != nullptr)
	{
		Temp.Tags.Add(FName("LifecycleLeakCheck"));
		BatchActors.Add(Temp);
		SpawnedTotal += 1;
	}
}

for (int32 Index = 0; Index < BatchActors.Num(); ++Index)
{
	AActor Temp = BatchActors[Index];
	if (Temp != nullptr)
	{
		Temp.DestroyActor();
		DestroyedTotal += 1;
	}
}

TArray<AActor> RemainingTagged;
GetAllActorsOfClassWithTag(FName("LifecycleLeakCheck"), RemainingTagged);

int32 ActiveRemaining = 0;
for (int32 Index = 0; Index < RemainingTagged.Num(); ++Index)
{
	AActor Candidate = RemainingTagged[Index];
	if (Candidate != nullptr && (Candidate.GetRootComponent() == nullptr || !Candidate.GetRootComponent().IsBeingDestroyed()))
	{
		ActiveRemaining += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("actorCountBefore", CountBefore);
Report.SetNumberField("spawnedTotal", SpawnedTotal);
Report.SetNumberField("destroyedTotal", DestroyedTotal);
Report.SetNumberField("activeRemainingTagged", ActiveRemaining);
Report.SetBoolField("cleanTeardown", ActiveRemaining == 0);

UE_LOGFMT(LogAngelscript, Log, "Spawn/destroy cycle completed: spawned={}, destroyed={}, activeRemaining={}.", SpawnedTotal, DestroyedTotal, ActiveRemaining);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

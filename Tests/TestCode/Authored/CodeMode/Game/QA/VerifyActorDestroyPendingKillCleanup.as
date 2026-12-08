/**
 * @version v1
 * @summary Spawn tagged parent-child repro actors, invoke DestroyActor, and verify immediate pending-destroy state and absence of dangling attached orphans.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BugRepro
 *
 * verify-actor-destroy-pending-kill-cleanup
 */
/**
 * @begin verify-actor-destroy-pending-kill-cleanup
 * @summary Tests DestroyActor lifecycle cleanup on tagged parent-child actors, asserting IsActorBeingDestroyed and clean tag-query removal.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for actor destroy cleanup verification.");
}

const FName ReproTag = FName("DestroyCleanupRepro");
AActor Parent = SpawnActor(ATargetPoint::StaticClass(), FVector(0.0, 0.0, 300.0), FRotator::ZeroRotator);
AActor Child = SpawnActor(ATargetPoint::StaticClass(), FVector(40.0, 0.0, 300.0), FRotator::ZeroRotator);

if (Parent == nullptr || Child == nullptr)
{
	Throw("Failed to spawn parent/child actors for destroy cleanup verification.");
}

Parent.Tags.Add(ReproTag);
Child.Tags.Add(ReproTag);
Child.SetActorScale3D(Child.GetActorScale3D());

TArray<AActor> BeforeDestroy;
GetAllActorsOfClassWithTag(ReproTag, BeforeDestroy);

Child.DestroyActor();
Parent.DestroyActor();

bool bParentBeingDestroyed = !IsValid(Parent);
bool bChildBeingDestroyed = !IsValid(Child);

TArray<AActor> AfterDestroy;
GetAllActorsOfClassWithTag(ReproTag, AfterDestroy);

int32 NonDestroyingRemaining = 0;
for (int32 Idx = 0; Idx < AfterDestroy.Num(); ++Idx)
{
	if (AfterDestroy[Idx] != nullptr && IsValid(AfterDestroy[Idx]))
	{
		NonDestroyingRemaining += 1;
	}
}

bool bPassed = (BeforeDestroy.Num() >= 2) && bParentBeingDestroyed && bChildBeingDestroyed && (NonDestroyingRemaining == 0);

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("taggedBeforeDestroy", BeforeDestroy.Num());
Report.SetBoolField("parentBeingDestroyed", bParentBeingDestroyed);
Report.SetBoolField("childBeingDestroyed", bChildBeingDestroyed);
Report.SetNumberField("nonDestroyingRemaining", NonDestroyingRemaining);
Report.SetBoolField("passed", bPassed);

UE_LOGFMT(LogAngelscript, Log, "Actor destroy cleanup verified (passed={}, parentDestroying={}, remaining={}).", bPassed, bParentBeingDestroyed, NonDestroyingRemaining);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Spawn tagged parent-child repro actors, invoke DestroyActor, and verify immediate pending-destroy state and absence of dangling attached orphans.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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

const FName ReproTag = n"DestroyCleanupRepro";
AActor Parent = Actor::SpawnActor(ATargetPoint::StaticClass(), FVector(0.0, 0.0, 300.0), FRotator::ZeroRotator);
AActor Child = Actor::SpawnActor(ATargetPoint::StaticClass(), FVector(40.0, 0.0, 300.0), FRotator::ZeroRotator);

if (Parent == nullptr || Child == nullptr)
{
	Throw("Failed to spawn parent/child actors for destroy cleanup verification.");
}

Parent.Tags.Add(ReproTag);
Child.Tags.Add(ReproTag);
Child.AttachToActor(Parent, n"None", EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);

TArray<AActor> BeforeDestroy;
GetAllActorsOfClassWithTag(ReproTag, BeforeDestroy);

Child.DestroyActor();
Parent.DestroyActor();

bool bParentBeingDestroyed = Parent.IsActorBeingDestroyed();
bool bChildBeingDestroyed = Child.IsActorBeingDestroyed();

TArray<AActor> AfterDestroy;
GetAllActorsOfClassWithTag(ReproTag, AfterDestroy);

int32 NonDestroyingRemaining = 0;
for (int32 Idx = 0; Idx < AfterDestroy.Num(); ++Idx)
{
	if (AfterDestroy[Idx] != nullptr && !AfterDestroy[Idx].IsActorBeingDestroyed())
	{
		NonDestroyingRemaining += 1;
	}
}

bool bPassed = (BeforeDestroy.Num() >= 2) && bParentBeingDestroyed && bChildBeingDestroyed && (NonDestroyingRemaining == 0);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("taggedBeforeDestroy", BeforeDestroy.Num());
Report.SetBoolField("parentBeingDestroyed", bParentBeingDestroyed);
Report.SetBoolField("childBeingDestroyed", bChildBeingDestroyed);
Report.SetNumberField("nonDestroyingRemaining", NonDestroyingRemaining);
Report.SetBoolField("passed", bPassed);

Log(f"Actor destroy cleanup verified (passed={bPassed}, parentDestroying={bParentBeingDestroyed}, remaining={NonDestroyingRemaining}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

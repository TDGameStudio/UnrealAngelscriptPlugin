/**
 * @version v1
 * @summary Inspects actor lifespans and destruction states across the active world to identify timed-expiry or pending-destroy actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-actor-lifespan-and-pending-destroy-state
 */
/**
 * @begin audit-actor-lifespan-and-pending-destroy-state
 * @summary Queries GetLifeSpan and IsActorBeingDestroyed on every world actor to report expiring actors and actors currently mid-teardown.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for lifespan audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ExpiringCount = 0;
int32 BeingDestroyedCount = 0;
FJsonArray LifespanEntries;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	float32 RemainingLife = Actor.GetLifeSpan();
	bool bBeingDestroyed = Actor.IsActorBeingDestroyed();

	if (RemainingLife > 0.0)
	{
		ExpiringCount += 1;
	}
	if (bBeingDestroyed)
	{
		BeingDestroyedCount += 1;
	}

	if (RemainingLife > 0.0 || bBeingDestroyed)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName());
		Item.SetNumberField("remainingLifeSpanSec", RemainingLife);
		Item.SetBoolField("isBeingDestroyed", bBeingDestroyed);
		LifespanEntries.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("worldTimeSeconds", World.GetTimeSeconds());
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("expiringActorCount", ExpiringCount);
Report.SetNumberField("beingDestroyedCount", BeingDestroyedCount);
Report.SetArrayField("entries", LifespanEntries);

Log(f"Lifespan audit in {World.GetName()}: {ExpiringCount} expiring actors, {BeingDestroyedCount} being destroyed.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

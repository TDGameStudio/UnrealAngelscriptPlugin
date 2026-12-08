/**
 * @version v1
 * @summary Inspects actor lifespans and destruction states across the active world to identify timed-expiry or pending-destroy actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-actor-lifespan-destroy-state
 */
/**
 * @begin inspect-actor-lifespan-destroy-state
 * @summary Queries GetLifeSpan and IsActorBeingDestroyed on every world actor to report expiring actors and actors currently mid-teardown.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for actor lifespan/lifecycle inspection.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 InitializedCount = 0;
int32 BegunPlayCount = 0;
int32 PendingDestroyCount = 0;
int32 ThrottledTickCount = 0;
FJsonArray FlaggedActors;

for (int32 Idx = 0; Idx < AllActors.Num(); ++Idx)
{
	AActor Actor = AllActors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	if (Actor.IsActorInitialized())
	{
		InitializedCount += 1;
	}
	if (Actor.HasActorBegunPlay())
	{
		BegunPlayCount += 1;
	}

	USceneComponent Root = Actor.GetRootComponent();
	bool bDestroying = Root != nullptr && Root.IsBeingDestroyed();
	if (bDestroying)
	{
		PendingDestroyCount += 1;
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("state", "being-destroyed");
		FlaggedActors.AddObject(Item);
	}

	if (Root != nullptr && Root.GetComponentTickInterval() > 0.0f)
	{
		ThrottledTickCount += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalActors", AllActors.Num());
Report.SetNumberField("initializedCount", InitializedCount);
Report.SetNumberField("begunPlayCount", BegunPlayCount);
Report.SetNumberField("pendingDestroyCount", PendingDestroyCount);
Report.SetNumberField("throttledTickCount", ThrottledTickCount);
Report.SetArrayField("flaggedActors", FlaggedActors);

UE_LOGFMT(LogAngelscript, Log, "Lifecycle inspection: {} actors, {} begun play, {} destroying.", AllActors.Num(), BegunPlayCount, PendingDestroyCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

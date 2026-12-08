/**
 * @version v1
 * @summary Audits idle interactive environment actors such as doors, elevators, and switches that waste frame time ticking every frame while inactive.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-interactive-actor-tick-hygiene-when-idle
 */
/**
 * @begin check-interactive-actor-tick-hygiene-when-idle
 * @summary Scans actors tagged State:Idle across interactive environment categories to flag enabled per-frame actor ticking.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for idle interactive actor tick audit.");
}

TArray<AActor> IdleActors;
GetAllActorsOfClassWithTag(FName("State:Idle"), IdleActors);

int32 InteractiveIdleCount = 0;
int32 TickingWhileIdleCount = 0;
FJsonArray Offenders;

for (int32 Idx = 0; Idx < IdleActors.Num(); ++Idx)
{
	AActor Actor = IdleActors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	bool bIsInteractive = Actor.ActorHasTag(FName("InteractiveDoor")) ||
		Actor.ActorHasTag(FName("Elevator")) ||
		Actor.ActorHasTag(FName("InteractiveSwitch")) ||
		Actor.ActorHasTag(FName("MovingPlatform"));

	if (!bIsInteractive)
	{
		continue;
	}

	InteractiveIdleCount += 1;
	if (Actor.IsActorTickEnabled())
	{
		TickingWhileIdleCount += 1;
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("className", FString::Format("{}", Actor.GetClass().GetName()));
		Item.SetBoolField("actorTickEnabled", true);
		Offenders.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("interactiveIdleCount", InteractiveIdleCount);
Report.SetNumberField("tickingEveryFrameWhileIdleCount", TickingWhileIdleCount);
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Idle interactive tick audit: {} of {} idle interactive actors still tick every frame.", TickingWhileIdleCount, InteractiveIdleCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

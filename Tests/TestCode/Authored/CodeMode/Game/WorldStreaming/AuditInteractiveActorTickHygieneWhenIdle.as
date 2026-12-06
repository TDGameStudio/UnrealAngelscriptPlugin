/**
 * @version v1
 * @summary Audits idle interactive environment actors such as doors, elevators, and switches that waste frame time ticking every frame while inactive.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-interactive-actor-tick-hygiene-when-idle
 */
/**
 * @begin audit-interactive-actor-tick-hygiene-when-idle
 * @summary Scans actors tagged State:Idle across interactive environment categories to flag enabled per-frame actor ticking.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for idle interactive actor tick audit.");
}

TArray<AActor> IdleActors;
GetAllActorsOfClassWithTag(n"State:Idle", IdleActors);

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

	bool bIsInteractive = Actor.ActorHasTag(n"InteractiveDoor") ||
		Actor.ActorHasTag(n"Elevator") ||
		Actor.ActorHasTag(n"InteractiveSwitch") ||
		Actor.ActorHasTag(n"MovingPlatform");

	if (!bIsInteractive)
	{
		continue;
	}

	InteractiveIdleCount += 1;
	if (Actor.IsActorTickEnabled())
	{
		float32 TickInterval = Actor.GetActorTickInterval();
		if (TickInterval <= 0.0f)
		{
			TickingWhileIdleCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("className", f"{Actor.GetClass().GetName()}");
			Item.SetNumberField("tickIntervalSec", TickInterval);
			Offenders.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("interactiveIdleCount", InteractiveIdleCount);
Report.SetNumberField("tickingEveryFrameWhileIdleCount", TickingWhileIdleCount);
Report.SetArrayField("offenders", Offenders);

Log(f"Idle interactive tick audit: {TickingWhileIdleCount} of {InteractiveIdleCount} idle interactive actors still tick every frame.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

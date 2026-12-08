/**
 * @version v1
 * @summary Generates an executive lifecycle snapshot of the current world covering actors, components, ticking, visibility, attachment, and tags.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * dump-world-actor-lifecycle-summary
 */
/**
 * @begin dump-world-actor-lifecycle-summary
 * @summary Computes high-level world actor and component KPIs including hidden, ticking, attached, owned, and tagged actor totals.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for lifecycle summary.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 TotalComponents = 0;
int32 HiddenActors = 0;
int32 TickingActors = 0;
int32 AttachedActors = 0;
int32 OwnedActors = 0;
int32 TaggedActors = 0;
int32 RootedActors = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	if (Actor.GetRootComponent() != nullptr)
	{
		RootedActors += 1;
	}
	if (Actor.IsHidden())
	{
		HiddenActors += 1;
	}
	if (Actor.IsActorTickEnabled())
	{
		TickingActors += 1;
	}
	if (Actor.GetAttachParentActor() != nullptr)
	{
		AttachedActors += 1;
	}
	if (Actor.GetOwner() != nullptr)
	{
		OwnedActors += 1;
	}
	if (Actor.Tags.Num() > 0)
	{
		TaggedActors += 1;
	}

	TArray<UActorComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	TotalComponents += Comps.Num();
}

float64 AvgComponentsPerActor = AllActors.Num() > 0 ? float64(TotalComponents) / float64(AllActors.Num()) : 0.0;

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("worldType", int32(World.GetWorldType()));
Report.SetNumberField("netMode", int32(World.GetNetMode()));
Report.SetNumberField("totalActors", AllActors.Num());
Report.SetNumberField("totalComponents", TotalComponents);
Report.SetNumberField("avgComponentsPerActor", AvgComponentsPerActor);
Report.SetNumberField("rootedActors", RootedActors);
Report.SetNumberField("hiddenActors", HiddenActors);
Report.SetNumberField("tickingActors", TickingActors);
Report.SetNumberField("attachedActors", AttachedActors);
Report.SetNumberField("ownedActors", OwnedActors);
Report.SetNumberField("taggedActors", TaggedActors);

UE_LOGFMT(LogAngelscript, Log, "World lifecycle summary for {}: {} actors, {} components, {} ticking, {} hidden.", World.GetName(), AllActors.Num(), TotalComponents, TickingActors, HiddenActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

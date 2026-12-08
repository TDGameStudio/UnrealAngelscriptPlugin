/**
 * @version v1
 * @summary Audit all actors and components in the active world for unexpected RootSet flags that prevent garbage collection after level teardown.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-rooted-actors-and-components
 */
/**
 * @begin check-rooted-actors-and-components
 * @summary Scans world actors and their components for GetIsRooted() objects and reports every rooted path that could pin the level in memory.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for rooted actor and component audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray RootedActors;
FJsonArray RootedComponents;
int32 TotalComponents = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor CurrentActor = Actors[ActorIdx];
	if (CurrentActor == nullptr)
	{
		continue;
	}

	if (CurrentActor.GetIsRooted())
	{
		FJsonObject Entry;
		Entry.SetStringField("name", CurrentActor.GetActorNameOrLabel());
		Entry.SetStringField("class", CurrentActor.GetClass().GetName().ToString());
		Entry.SetStringField("path", CurrentActor.GetPathName());
		Entry.SetBoolField("isTransient", CurrentActor.IsTransient());
		RootedActors.AddObject(Entry);
	}

	TArray<UActorComponent> Components;
	CurrentActor.GetComponentsByClass(Components);
	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		UActorComponent Comp = Components[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		TotalComponents += 1;
		if (Comp.GetIsRooted())
		{
			FJsonObject CompEntry;
			CompEntry.SetStringField("owner", CurrentActor.GetActorNameOrLabel());
			CompEntry.SetStringField("component", Comp.GetName().ToString());
			CompEntry.SetStringField("class", Comp.GetClass().GetName().ToString());
			CompEntry.SetStringField("path", Comp.GetPathName());
			RootedComponents.AddObject(CompEntry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("scannedComponents", TotalComponents);
Report.SetNumberField("rootedActorCount", RootedActors.Num());
Report.SetNumberField("rootedComponentCount", RootedComponents.Num());
Report.SetArrayField("rootedActors", RootedActors);
Report.SetArrayField("rootedComponents", RootedComponents);

if (RootedActors.Num() > 0 || RootedComponents.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} rooted actors and {} rooted components in world {}.", RootedActors.Num(), RootedComponents.Num(), World.GetName().ToString());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Rooted audit passed cleanly across {} actors and {} components.", Actors.Num(), TotalComponents);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

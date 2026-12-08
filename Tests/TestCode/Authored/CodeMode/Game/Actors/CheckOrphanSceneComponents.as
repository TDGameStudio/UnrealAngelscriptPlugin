/**
 * @version v1
 * @summary Audits level actors for missing root components and unattached orphan scene components floating outside the actor hierarchy.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-orphan-scene-components
 */
/**
 * @begin check-orphan-scene-components
 * @summary Inspects every actor root component and scene component attach parent to identify broken component trees.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for scene component attachment audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 MissingRootCount = 0;
int32 OrphanSceneCompCount = 0;
FJsonArray MissingRootActors;
FJsonArray OrphanComponents;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	USceneComponent RootComp = Actor.GetRootComponent();
	TArray<USceneComponent> SceneComps;
	Actor.GetComponentsByClass(SceneComps);

	if (RootComp == nullptr)
	{
		if (SceneComps.Num() > 0)
		{
			MissingRootCount += 1;
			FJsonObject NoRootItem;
			NoRootItem.SetStringField("actor", Actor.GetActorNameOrLabel());
			NoRootItem.SetStringField("className", FString::Format("{}", Actor.GetClass().GetName()));
			NoRootItem.SetNumberField("floatingSceneComponents", SceneComps.Num());
			MissingRootActors.AddObject(NoRootItem);
		}
		continue;
	}

	for (int32 CompIdx = 0; CompIdx < SceneComps.Num(); ++CompIdx)
	{
		USceneComponent Comp = SceneComps[CompIdx];
		if (Comp == nullptr || Comp == RootComp)
		{
			continue;
		}

		if (Comp.GetAttachParent() == nullptr)
		{
			OrphanSceneCompCount += 1;
			FJsonObject OrphanItem;
			OrphanItem.SetStringField("actor", Actor.GetActorNameOrLabel());
			OrphanItem.SetStringField("component", FString::Format("{}", Comp.GetName()));
			OrphanItem.SetStringField("componentClass", FString::Format("{}", Comp.GetClass().GetName()));
			OrphanComponents.AddObject(OrphanItem);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("missingRootWithSceneComps", MissingRootCount);
Report.SetNumberField("orphanSceneComponentCount", OrphanSceneCompCount);
Report.SetArrayField("missingRootActors", MissingRootActors);
Report.SetArrayField("orphanComponents", OrphanComponents);

UE_LOGFMT(LogAngelscript, Log, "Scene component hygiene: {} rootless actors with scene components, {} unattached scene components.", MissingRootCount, OrphanSceneCompCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

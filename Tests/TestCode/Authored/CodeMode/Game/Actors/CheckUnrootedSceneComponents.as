/**
 * @version v1
 * @summary Detects USceneComponents that are neither the actor's RootComponent nor attached to any parent scene component.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-unrooted-scene-components
 */
/**
 * @begin check-unrooted-scene-components
 * @summary Scans all actors in the world for floating non-root USceneComponents with GetAttachParent equal to nullptr.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ScannedSceneComps = 0;
FJsonArray DetachedList;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	USceneComponent Root = Actor.GetRootComponent();
	TArray<USceneComponent> SceneComps;
	Actor.GetComponentsByClass(SceneComps);

	for (int32 CompIndex = 0; CompIndex < SceneComps.Num(); ++CompIndex)
	{
		USceneComponent Comp = SceneComps[CompIndex];
		if (Comp == nullptr)
		{
			continue;
		}

		ScannedSceneComps += 1;
		if (Comp == Root)
		{
			continue;
		}

		if (Comp.GetAttachParent() == nullptr)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("actorClass", FString::Format("{}", Actor.GetClass().GetName()));
			Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
			Item.SetStringField("componentClass", FString::Format("{}", Comp.GetClass().GetName()));
			Item.SetBoolField("isVisualization", Comp.IsVisualizationComponent());
			DetachedList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("scannedSceneComponents", ScannedSceneComps);
Report.SetNumberField("detachedComponentCount", DetachedList.Num());
Report.SetArrayField("detachedComponents", DetachedList);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} scene components across {} actors; found {} detached non-root components.", ScannedSceneComps, AllActors.Num(), DetachedList.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

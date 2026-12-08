/**
 * @version v1
 * @summary Walks USceneComponent parent chains on every world actor to measure attachment nesting depth and flag deep component trees.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-scene-hierarchy-depth
 */
/**
 * @begin check-scene-hierarchy-depth
 * @summary Computes maximum USceneComponent::GetAttachParent chain depth per actor and reports any actor exceeding a nesting depth of five.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 MaxDepthThreshold = 5;
int32 GlobalMaxDepth = 0;
FJsonArray DeepActors;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USceneComponent> SceneComps;
	Actor.GetComponentsByClass(SceneComps);
	int32 ActorMaxDepth = 0;
	FString DeepestCompName = "";

	for (int32 CompIndex = 0; CompIndex < SceneComps.Num(); ++CompIndex)
	{
		USceneComponent Comp = SceneComps[CompIndex];
		if (Comp == nullptr)
		{
			continue;
		}

		int32 Depth = 0;
		USceneComponent Cursor = Comp.GetAttachParent();
		while (Cursor != nullptr && Depth < 64)
		{
			Depth += 1;
			Cursor = Cursor.GetAttachParent();
		}

		if (Depth > ActorMaxDepth)
		{
			ActorMaxDepth = Depth;
			DeepestCompName = FString::Format("{}", Comp.GetName());
		}
	}

	if (ActorMaxDepth > GlobalMaxDepth)
	{
		GlobalMaxDepth = ActorMaxDepth;
	}

	if (ActorMaxDepth > MaxDepthThreshold)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetNumberField("maxDepth", ActorMaxDepth);
		Item.SetStringField("deepestComponent", DeepestCompName);
		Item.SetNumberField("sceneComponentCount", SceneComps.Num());
		DeepActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("depthThreshold", MaxDepthThreshold);
Report.SetNumberField("globalMaxDepth", GlobalMaxDepth);
Report.SetNumberField("deepActorCount", DeepActors.Num());
Report.SetArrayField("deepActors", DeepActors);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} actors: global max scene hierarchy depth is {}; {} exceeded threshold {}.", AllActors.Num(), GlobalMaxDepth, DeepActors.Num(), MaxDepthThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

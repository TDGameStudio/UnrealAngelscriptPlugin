/**
 * @version v1
 * @summary Identifies USceneComponent hub nodes with high direct child counts that can trigger expensive transform propagation cascades.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-high-child-count-scene-hubs
 */
/**
 * @begin check-high-child-count-scene-hubs
 * @summary Checks GetNumChildrenComponents on every USceneComponent in the world and lists hub components exceeding six direct children.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ChildHubThreshold = 6;
int32 MaxChildrenSeen = 0;
FJsonArray HubNodes;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USceneComponent> SceneComps;
	Actor.GetComponentsByClass(SceneComps);
	for (int32 CompIndex = 0; CompIndex < SceneComps.Num(); ++CompIndex)
	{
		USceneComponent Comp = SceneComps[CompIndex];
		if (Comp == nullptr)
		{
			continue;
		}

		int32 DirectChildren = Comp.GetNumChildrenComponents();
		if (DirectChildren > MaxChildrenSeen)
		{
			MaxChildrenSeen = DirectChildren;
		}

		if (DirectChildren >= ChildHubThreshold)
		{
			FJsonObject HubObj;
			HubObj.SetStringField("actor", Actor.GetActorNameOrLabel());
			HubObj.SetStringField("component", FString::Format("{}", Comp.GetName()));
			HubObj.SetStringField("componentClass", FString::Format("{}", Comp.GetClass().GetName()));
			HubObj.SetNumberField("directChildCount", DirectChildren);
			HubObj.SetBoolField("isRoot", Comp == Actor.GetRootComponent());
			HubNodes.AddObject(HubObj);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("threshold", ChildHubThreshold);
Report.SetNumberField("maxDirectChildrenSeen", MaxChildrenSeen);
Report.SetNumberField("hubNodeCount", HubNodes.Num());
Report.SetArrayField("hubNodes", HubNodes);

UE_LOGFMT(LogAngelscript, Log, "Found {} scene component hubs with >= {} direct children (max seen: {}).", HubNodes.Num(), ChildHubThreshold, MaxChildrenSeen);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

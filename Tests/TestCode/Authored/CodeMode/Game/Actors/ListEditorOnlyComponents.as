/**
 * @version v1
 * @summary Separates visualization and editor-only components from runtime components to measure true runtime component overhead per actor.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * list-editor-only-components
 */
/**
 * @begin list-editor-only-components
 * @summary Filters USceneComponent::IsVisualizationComponent and UActorComponent::IsEditorOnly across the level to report runtime versus editor-only budgets.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 RuntimeCount = 0;
int32 VisualizationCount = 0;
int32 EditorOnlyCount = 0;
FJsonArray EditorHeavyActors;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UActorComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	int32 ActorEditorOnly = 0;
	int32 ActorViz = 0;

	for (int32 CompIndex = 0; CompIndex < Comps.Num(); ++CompIndex)
	{
		UActorComponent Comp = Comps[CompIndex];
		if (Comp == nullptr)
		{
			continue;
		}

		bool bIsViz = Comp.IsVisualizationComponent();
		bool bIsEditorOnly = Comp.IsEditorOnly();

		if (bIsViz)
		{
			VisualizationCount += 1;
			ActorViz += 1;
		}
		else if (bIsEditorOnly)
		{
			EditorOnlyCount += 1;
			ActorEditorOnly += 1;
		}
		else
		{
			RuntimeCount += 1;
		}
	}

	if (ActorEditorOnly + ActorViz >= 3)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetNumberField("visualizationCount", ActorViz);
		Item.SetNumberField("editorOnlyCount", ActorEditorOnly);
		Item.SetNumberField("totalComponents", Comps.Num());
		EditorHeavyActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("runtimeComponentCount", RuntimeCount);
Report.SetNumberField("visualizationComponentCount", VisualizationCount);
Report.SetNumberField("editorOnlyComponentCount", EditorOnlyCount);
Report.SetArrayField("editorHeavyActors", EditorHeavyActors);

UE_LOGFMT(LogAngelscript, Log, "Component budget split: Runtime={}, Visualization={}, EditorOnly={}.", RuntimeCount, VisualizationCount, EditorOnlyCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

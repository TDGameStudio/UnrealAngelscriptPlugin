/**
 * @version v1
 * @summary Queries GEditor selection sets for selected actors, components, and objects to audit selection consistency and class distribution.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * inspect-editor-selection-actors-components-objects
 */
/**
 * @begin inspect-editor-selection-actors-components-objects
 * @summary Reads GEditor GetSelectedActors, GetSelectedComponents, and GetSelectedObjects to verify alignment and summarize selected classes.
 * @topic CodeMode
 */
TArray<AActor> SelectedActors;
TArray<UActorComponent> SelectedComponents;
TArray<UObject> SelectedObjects;

EditorSelection::GetSelectedActors(SelectedActors);
EditorSelection::GetSelectedComponents(SelectedComponents);
EditorSelection::GetSelectedObjects(SelectedObjects);

TMap<FString, int32> ActorClassHistogram;
FJsonArray ActorList;

for (int32 Idx = 0; Idx < SelectedActors.Num(); ++Idx)
{
	AActor Actor = SelectedActors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	FString ClassName = Actor.GetClass().GetName();
	int32 Prev = ActorClassHistogram.Contains(ClassName) ? ActorClassHistogram[ClassName] : 0;
	ActorClassHistogram.Add(ClassName, Prev + 1);

	if (ActorList.Num() < 40)
	{
		FJsonObject Item;
		Item.SetStringField("label", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", ClassName);
		Item.SetBoolField("isHiddenEd", Actor.IsHidden());
		ActorList.AddObject(Item);
	}
}

FJsonObject ClassHistogramJson;
for (auto& __Pair : ActorClassHistogram)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	ClassHistogramJson.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("selectedActorCount", SelectedActors.Num());
Report.SetNumberField("selectedComponentCount", SelectedComponents.Num());
Report.SetNumberField("selectedObjectCount", SelectedObjects.Num());
Report.SetObjectField("actorClasses", ClassHistogramJson);
Report.SetArrayField("selectedActors", ActorList);

UE_LOGFMT(LogAngelscript, Log, "GEditor selection: {} actors, {} components, {} objects.", SelectedActors.Num(), SelectedComponents.Num(), SelectedObjects.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

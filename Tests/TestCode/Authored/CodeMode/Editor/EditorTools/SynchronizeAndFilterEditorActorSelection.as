/**
 * @version v1
 * @summary Filters the active GEditor actor selection to retain only movable static mesh actors and updates the selection set cleanly.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorActor
 *
 * synchronize-and-filter-editor-actor-selection
 */
/**
 * @begin synchronize-and-filter-editor-actor-selection
 * @summary Reads UEditorActorSubsystem selected level actors, filters for movable AStaticMeshActor instances, and reapplies the filtered selection.
 * @topic CodeMode
 */
TArray<AActor> InitialSelection = CodeMode::Editor::GetSelectedActors();
TArray<AActor> FilteredActors;
FJsonArray RetainedLabels;
FJsonArray ExcludedLabels;

for (int32 Idx = 0; Idx < InitialSelection.Num(); ++Idx)
{
	AActor Actor = InitialSelection[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	AStaticMeshActor MeshActor = Cast<AStaticMeshActor>(Actor);
	bool bKeep = MeshActor != nullptr && MeshActor.StaticMeshComponent != nullptr && MeshActor.StaticMeshComponent.Mobility == EComponentMobility::Movable;
	if (bKeep)
	{
		FilteredActors.Add(Actor);
		RetainedLabels.AddString(Actor.GetActorNameOrLabel());
	}
	else
	{
		ExcludedLabels.AddString(Actor.GetActorNameOrLabel());
	}
}

CodeMode::Editor::SetSelectedActors(FilteredActors);

FJsonObject Report;
Report.SetNumberField("initialSelectedCount", InitialSelection.Num());
Report.SetNumberField("retainedMovableMeshCount", FilteredActors.Num());
Report.SetNumberField("excludedCount", ExcludedLabels.Num());
Report.SetArrayField("retainedActors", RetainedLabels);
Report.SetArrayField("excludedActors", ExcludedLabels);

UE_LOGFMT(LogAngelscript, Log, "Filtered editor selection from {} actors down to {} movable StaticMeshActors.", InitialSelection.Num(), FilteredActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

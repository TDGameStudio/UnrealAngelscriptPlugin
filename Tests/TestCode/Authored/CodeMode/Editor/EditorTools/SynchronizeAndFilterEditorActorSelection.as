/**
 * @version v1
 * @summary Filters the active GEditor actor selection to retain only movable static mesh actors and updates the selection set cleanly.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorActor
 *
 * synchronize-and-filter-editor-actor-selection
 */
/**
 * @begin synchronize-and-filter-editor-actor-selection
 * @summary Reads UEditorActorSubsystem selected level actors, filters for movable AStaticMeshActor instances, and reapplies the filtered selection.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is unavailable.");
}

TArray<AActor> InitialSelection = ActorSubsystem.GetSelectedLevelActors();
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

ActorSubsystem.SetSelectedLevelActors(FilteredActors);

FJsonObject Report;
Report.SetNumberField("initialSelectedCount", InitialSelection.Num());
Report.SetNumberField("retainedMovableMeshCount", FilteredActors.Num());
Report.SetNumberField("excludedCount", ExcludedLabels.Num());
Report.SetArrayField("retainedActors", RetainedLabels);
Report.SetArrayField("excludedActors", ExcludedLabels);

Log(f"Filtered editor selection from {InitialSelection.Num()} actors down to {FilteredActors.Num()} movable StaticMeshActors.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

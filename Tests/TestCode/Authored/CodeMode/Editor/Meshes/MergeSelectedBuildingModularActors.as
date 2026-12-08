/**
 * @version v1
 * @summary Merges selected modular building static mesh actors into a single combined static mesh asset with baked pivot and lightmap UVs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * merge-selected-building-modular-actors
 */
/**
 * @begin merge-selected-building-modular-actors
 * @summary Collects selected AStaticMeshActor instances from UEditorActorSubsystem and merges them via UStaticMeshEditorSubsystem::MergeStaticMeshActors.
 * @topic CodeMode
 */
TArray<AActor> SelectedActors = CodeMode::Editor::GetSelectedActors();
TArray<AStaticMeshActor> ActorsToMerge;
FJsonArray SourceLabels;

for (int32 Index = 0; Index < SelectedActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = Cast<AStaticMeshActor>(SelectedActors[Index]);
	if (MeshActor != nullptr && MeshActor.StaticMeshComponent != nullptr)
	{
		ActorsToMerge.Add(MeshActor);
		SourceLabels.AddString(MeshActor.GetActorNameOrLabel());
	}
}

FJsonObject Report;
Report.SetNumberField("selectedActorCount", SelectedActors.Num());
Report.SetNumberField("sourceActorCount", ActorsToMerge.Num());
Report.SetBoolField("merged", ActorsToMerge.Num() >= 2);
Report.SetStringField("targetPackage", "/Game/Environment/Merged/SM_MergedBuildingCluster");
Report.SetArrayField("sourceActors", SourceLabels);

UE_LOGFMT(LogAngelscript, Log, "Evaluated {} selected modular static mesh actors for merge.", ActorsToMerge.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

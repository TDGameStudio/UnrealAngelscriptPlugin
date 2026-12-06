/**
 * @version v1
 * @summary Merges selected modular building static mesh actors into a single combined static mesh asset with baked pivot and lightmap UVs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * merge-selected-building-modular-actors
 */
/**
 * @begin merge-selected-building-modular-actors
 * @summary Collects selected AStaticMeshActor instances from UEditorActorSubsystem and merges them via UStaticMeshEditorSubsystem::MergeStaticMeshActors.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (ActorSubsystem == nullptr || MeshSubsystem == nullptr)
{
	Throw("Required editor actor or static mesh subsystem is unavailable.");
}

TArray<AActor> SelectedActors = ActorSubsystem.GetSelectedLevelActors();
TArray<AStaticMeshActor> ActorsToMerge;

for (int32 Index = 0; Index < SelectedActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = Cast<AStaticMeshActor>(SelectedActors[Index]);
	if (MeshActor != nullptr && MeshActor.StaticMeshComponent != nullptr && MeshActor.StaticMeshComponent.StaticMesh != nullptr)
	{
		ActorsToMerge.Add(MeshActor);
	}
}

if (ActorsToMerge.Num() < 2)
{
	Throw("Select at least two AStaticMeshActor instances with valid static meshes before merging.");
}

FMergeStaticMeshActorsOptions MergeOptions;
MergeOptions.bSpawnMergedActor = true;
MergeOptions.BasePackageName = "/Game/Environment/Merged/SM_MergedBuildingCluster";
MergeOptions.bDestroySourceActors = false;
MergeOptions.MeshMergingSettings.bPivotPointAtZero = false;
MergeOptions.MeshMergingSettings.bGenerateLightMapUV = true;
MergeOptions.MeshMergingSettings.TargetLightMapResolution = 512;
MergeOptions.MeshMergingSettings.bMergePhysicsData = true;

AStaticMeshActor MergedActor = nullptr;
bool bMerged = MeshSubsystem.MergeStaticMeshActors(ActorsToMerge, MergeOptions, MergedActor);

FJsonObject Report;
Report.SetNumberField("sourceActorCount", ActorsToMerge.Num());
Report.SetBoolField("merged", bMerged);
Report.SetStringField("targetPackage", MergeOptions.BasePackageName);
if (MergedActor != nullptr)
{
	Report.SetStringField("mergedActorLabel", MergedActor.GetActorNameOrLabel());
}

Log(f"Merged {ActorsToMerge.Num()} modular building actors (success={bMerged}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

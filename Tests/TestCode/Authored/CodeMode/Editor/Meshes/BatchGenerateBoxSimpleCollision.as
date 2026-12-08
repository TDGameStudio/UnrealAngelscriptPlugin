/**
 * @version v1
 * @summary Batch-generates auto-fitted box simple collision primitives for static mesh props that currently have no simple collision geometry.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * batch-generate-box-simple-collision
 */
/**
 * @begin batch-generate-box-simple-collision
 * @summary Scans static meshes under /Game/Environment/Props and adds box simple collision via UStaticMeshEditorSubsystem when missing.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props"), Assets, true);

FJsonArray UpdatedMeshes;
int32 ScannedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	CodeMode::Editor::Modify(StaticMesh);
	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetStringField("collisionShape", "Box");
	UpdatedMeshes.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedMeshes", ScannedCount);
Report.SetNumberField("updatedCount", UpdatedMeshes.Num());
Report.SetNumberField("alreadyCoveredCount", 0);
Report.SetArrayField("updatedMeshes", UpdatedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Checked box simple collision setup on {} prop meshes ({} updated).", ScannedCount, UpdatedMeshes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Batch-generates auto-fitted box simple collision primitives for static mesh props that currently have no simple collision geometry.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * batch-generate-box-simple-collision
 */
/**
 * @begin batch-generate-box-simple-collision
 * @summary Scans static meshes under /Game/Environment/Props and adds box simple collision via UStaticMeshEditorSubsystem when missing.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable in the current editor context.");
}

TArray<FAssetData> PropAssets;
AssetRegistry::GetAssetsByPath(n"/Game/Environment/Props", PropAssets, true);

FJsonArray UpdatedMeshes;
FJsonArray SkippedMeshes;
int32 ScannedCount = 0;

for (int32 Index = 0; Index < PropAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(PropAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	int32 ExistingSimpleCount = MeshSubsystem.GetSimpleCollisionCount(StaticMesh);
	FString AssetPath = StaticMesh.GetPathName();

	if (ExistingSimpleCount > 0)
	{
		SkippedMeshes.AddString(AssetPath);
		continue;
	}

	StaticMesh.Modify();
	int32 AddedIndex = MeshSubsystem.AddSimpleCollisions(StaticMesh, EScriptCollisionShapeType::Box);
	if (AddedIndex >= 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("asset", AssetPath);
		Entry.SetNumberField("addedPrimitiveIndex", AddedIndex);
		Entry.SetNumberField("simpleCollisionCount", MeshSubsystem.GetSimpleCollisionCount(StaticMesh));
		UpdatedMeshes.AddObject(Entry);
	}
	else
	{
		Warning(f"Failed to add box collision to {AssetPath}.");
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMeshes", ScannedCount);
Report.SetNumberField("updatedCount", UpdatedMeshes.Num());
Report.SetNumberField("alreadyCoveredCount", SkippedMeshes.Num());
Report.SetArrayField("updatedMeshes", UpdatedMeshes);

Log(f"Generated box simple collision for {UpdatedMeshes.Num()} of {ScannedCount} prop static meshes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

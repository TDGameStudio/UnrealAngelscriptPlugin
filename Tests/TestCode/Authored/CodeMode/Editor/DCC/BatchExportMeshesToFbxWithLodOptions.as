/**
 * @version v1
 * @summary Batch-exports StaticMesh assets under /Game/Art/ExportQueue to FBX with LOD and collision export options via UAssetExportTask.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * batch-export-meshes-to-fbx-with-lod-options
 */
/**
 * @begin batch-export-meshes-to-fbx-with-lod-options
 * @summary Configures UFbxExportOption and executes automated headless FBX exports for queued static meshes to Saved/Exports/FBX.
 * @topic CodeMode
 */
FString ExportRootDir = f"{FPaths::ProjectSavedDir()}Exports/FBX";

TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Art/ExportQueue", MeshAssets, true);

UFbxExportOption FbxOptions = ExportAudit::CreateDefaultFbxExportOption();
FbxOptions.bLevelOfDetail = true;
FbxOptions.bCollision = true;
FbxOptions.bASCII = false;
FbxOptions.bForceFrontXAxis = false;

FJsonArray ExportedFiles;
int32 SucceededCount = 0;
int32 FailedCount = 0;

for (int32 Index = 0; Index < MeshAssets.Num(); ++Index)
{
	UStaticMesh Mesh = Cast<UStaticMesh>(MeshAssets[Index].GetAsset());
	if (Mesh == nullptr)
	{
		continue;
	}

	FString OutputPath = f"{ExportRootDir}/{Mesh.GetName()}.fbx";
	UAssetExportTask Task = ExportAudit::CreateExportTask(Mesh, OutputPath, FbxOptions);
	Task.bAutomated = true;
	Task.bPrompt = false;
	Task.bReplaceIdentical = true;

	bool bExported = UExporter::RunAssetExportTask(Task);
	if (bExported)
	{
		SucceededCount += 1;
	}
	else
	{
		FailedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("meshPath", Mesh.GetPathName());
	Entry.SetStringField("outputFbx", OutputPath);
	Entry.SetNumberField("lodCount", Mesh.GetNumLODs());
	Entry.SetBoolField("exported", bExported);
	ExportedFiles.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("exportDirectory", ExportRootDir);
Report.SetNumberField("succeededCount", SucceededCount);
Report.SetNumberField("failedCount", FailedCount);
Report.SetArrayField("exportedFiles", ExportedFiles);

Log(f"Batch FBX export complete: {SucceededCount} succeeded, {FailedCount} failed to {ExportRootDir}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

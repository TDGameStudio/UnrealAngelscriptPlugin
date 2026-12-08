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
FString ExportRootDir = FString::Format("{}Exports/FBX", FPaths::ProjectSavedDir());

TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art/ExportQueue"), MeshAssets, true);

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

	FString OutputPath = FString::Format("{}/{}.fbx", ExportRootDir, Mesh.GetName());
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

UE_LOGFMT(LogAngelscript, Log, "Batch FBX export complete: {} succeeded, {} failed to {}.", SucceededCount, FailedCount, ExportRootDir);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

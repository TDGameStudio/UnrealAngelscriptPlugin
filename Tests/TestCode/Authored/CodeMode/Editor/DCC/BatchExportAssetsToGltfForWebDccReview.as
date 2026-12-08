/**
 * @version v1
 * @summary Batch-exports StaticMesh assets to binary GLB via UGLTFExporter for web and external DCC lookdev review with output size telemetry.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * batch-export-assets-to-gltf-for-web-dcc-review
 */
/**
 * @begin batch-export-assets-to-gltf-for-web-dcc-review
 * @summary Exports /Game/Art/LookdevReview static meshes to .glb with baked material textures and records exported file sizes and warnings.
 * @topic CodeMode
 */
FString GltfExportDir = FString::Format("{}Exports/GLTF", FPaths::ProjectSavedDir());

TArray<FAssetData> ReviewAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art/LookdevReview"), ReviewAssets, true);

UGLTFExportOptions ExportOptions = ExportAudit::CreateDefaultGltfExportOptions();
ExportOptions.bBakeMaterialInputs = true;
ExportOptions.bExportVertexColors = true;
ExportOptions.bUseMeshQuantization = true;

FJsonArray ExportResults;
int32 SucceededCount = 0;
int64 TotalExportBytes = 0;

for (int32 Index = 0; Index < ReviewAssets.Num(); ++Index)
{
	UStaticMesh Mesh = Cast<UStaticMesh>(ReviewAssets[Index].GetAsset());
	if (Mesh == nullptr)
	{
		continue;
	}

	FString OutputGlb = FString::Format("{}/{}.glb", GltfExportDir, Mesh.GetName());
	FGLTFExportMessages Messages;
	bool bExported = UGLTFExporter::ExportToGLTF(Mesh, OutputGlb, ExportOptions, Messages);

	int64 FileBytes = 0;
	if (bExported)
	{
		SucceededCount += 1;
		FileBytes = FileSystem::GetFileSize(OutputGlb);
		TotalExportBytes += FileBytes;
	}

	FJsonObject Entry;
	Entry.SetStringField("meshPath", Mesh.GetPathName());
	Entry.SetStringField("outputGlb", OutputGlb);
	Entry.SetBoolField("exported", bExported);
	Entry.SetNumberField("fileSizeBytes", FileBytes);
	Entry.SetNumberField("warningCount", Messages.Warnings.Num());
	ExportResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("exportDirectory", GltfExportDir);
Report.SetNumberField("succeededCount", SucceededCount);
Report.SetNumberField("totalExportBytes", TotalExportBytes);
Report.SetArrayField("results", ExportResults);

UE_LOGFMT(LogAngelscript, Log, "Exported {} static meshes to GLB ({} total bytes) in {}.", SucceededCount, TotalExportBytes, GltfExportDir);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

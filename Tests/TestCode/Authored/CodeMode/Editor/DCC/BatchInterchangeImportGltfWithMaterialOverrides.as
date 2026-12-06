/**
 * @version v1
 * @summary Batch-imports GLTF and GLB files via UInterchangeManager with material pipeline overrides parenting imported materials to project master shaders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * batch-interchange-import-gltf-with-material-overrides
 */
/**
 * @begin batch-interchange-import-gltf-with-material-overrides
 * @summary Runs automated Interchange imports on staged GLB assets with material instance parenting and texture import enabled.
 * @topic CodeMode
 */
FString GltfStagingDir = f"{FPaths::ProjectDir()}ArtSource/Staging/Lookdev";
FString DestContentPath = "/Game/Art/Lookdev/Imported";
FString MasterMaterialPath = "/Game/Materials/Master/M_MasterPBR.M_MasterPBR";

UInterchangeManager Manager = UInterchangeManager::GetInterchangeManagerScripted();
if (Manager == nullptr)
{
	Throw("UInterchangeManager is unavailable.");
}

TArray<FString> GlbFiles;
FileSystem::FindFilesRecursive(GltfStagingDir, "*.glb", GlbFiles);

UInterchangeGenericAssetsPipeline Pipeline = InterchangeAudit::CreateTransientGenericAssetsPipeline();
Pipeline.MaterialPipeline.bImportMaterials = true;
Pipeline.MaterialPipeline.MaterialImport = EInterchangeMaterialImportOption::ImportAsMaterialInstances;
Pipeline.MaterialPipeline.ParentMaterial = FSoftObjectPath(MasterMaterialPath);

FJsonArray Results;
int32 ImportedCount = 0;

for (int32 Index = 0; Index < GlbFiles.Num(); ++Index)
{
	UInterchangeSourceData SourceData = UInterchangeManager::CreateSourceData(GlbFiles[Index]);
	FImportAssetParameters Params;
	Params.bIsAutomated = true;
	Params.bReplaceExisting = true;
	Params.OverridePipelines.Add(Pipeline);

	bool bSuccess = Manager.ImportAsset(DestContentPath, SourceData, Params);
	if (bSuccess)
	{
		ImportedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("sourceFile", GlbFiles[Index]);
	Entry.SetBoolField("imported", bSuccess);
	Results.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("masterMaterial", MasterMaterialPath);
Report.SetNumberField("discoveredGlbCount", GlbFiles.Num());
Report.SetNumberField("importedCount", ImportedCount);
Report.SetArrayField("results", Results);

Log(f"Imported {ImportedCount} of {GlbFiles.Num()} GLB assets via Interchange with master material parenting.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

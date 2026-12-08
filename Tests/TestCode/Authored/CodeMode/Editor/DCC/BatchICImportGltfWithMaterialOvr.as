/**
 * @version v1
 * @summary Batch-imports GLTF and GLB files via UInterchangeManager with material pipeline overrides parenting imported materials to project master shaders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * batch-ic-import-gltf-with-material-ovr
 */
/**
 * @begin batch-ic-import-gltf-with-material-ovr
 * @summary Runs automated Interchange imports on staged GLB assets with material instance parenting and texture import enabled.
 * @topic CodeMode
 */
FString GltfStagingDir = FString::Format("{}ArtSource/Staging/Lookdev", FPaths::ProjectDir());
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

UE_LOGFMT(LogAngelscript, Log, "Imported {} of {} GLB assets via Interchange with master material parenting.", ImportedCount, GlbFiles.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

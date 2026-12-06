/**
 * @version v1
 * @summary Batch-imports staged FBX files into /Game/Art/Imported using UInterchangeManager with a configured UInterchangeGenericMeshPipeline.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * batch-ic-import-fbx-with-custom-pipeline
 */
/**
 * @begin batch-ic-import-fbx-with-custom-pipeline
 * @summary Discovers staged FBX source files on disk and runs automated headless Interchange imports with Nanite and collision generation settings.
 * @topic CodeMode
 */
FString StagingDir = f"{FPaths::ProjectDir()}ArtSource/Staging/Props";
FString DestContentPath = "/Game/Art/Imported/Props";

UInterchangeManager Manager = UInterchangeManager::GetInterchangeManagerScripted();
if (Manager == nullptr)
{
	Throw("UInterchangeManager is not initialized.");
}

TArray<FString> FbxFiles;
FileSystem::FindFilesRecursive(StagingDir, "*.fbx", FbxFiles);

UInterchangeGenericAssetsPipeline Pipeline = InterchangeAudit::CreateTransientGenericAssetsPipeline();
Pipeline.MeshPipeline.bBuildNanite = true;
Pipeline.MeshPipeline.bImportCollision = true;
Pipeline.MeshPipeline.bCombineStaticMeshes = true;

FJsonArray ImportResults;
int32 SucceededCount = 0;
int32 FailedCount = 0;

for (int32 Index = 0; Index < FbxFiles.Num(); ++Index)
{
	UInterchangeSourceData SourceData = UInterchangeManager::CreateSourceData(FbxFiles[Index]);
	FImportAssetParameters Params;
	Params.bIsAutomated = true;
	Params.bReplaceExisting = true;
	Params.OverridePipelines.Add(Pipeline);

	bool bImported = Manager.ImportAsset(DestContentPath, SourceData, Params);
	if (bImported)
	{
		SucceededCount += 1;
	}
	else
	{
		FailedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("sourceFile", FbxFiles[Index]);
	Entry.SetStringField("destinationPath", DestContentPath);
	Entry.SetBoolField("imported", bImported);
	ImportResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("stagingDirectory", StagingDir);
Report.SetNumberField("discoveredFbxCount", FbxFiles.Num());
Report.SetNumberField("succeededCount", SucceededCount);
Report.SetNumberField("failedCount", FailedCount);
Report.SetArrayField("results", ImportResults);

Log(f"Interchange FBX batch import finished: {SucceededCount} succeeded, {FailedCount} failed out of {FbxFiles.Num()} files.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Batches recompilation of materials with stale shader maps under a single FMaterialUpdateContext to prevent redundant render-proxy rebuilds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * batch-recompile-dirty-mats-update-context
 */
/**
 * @begin batch-recompile-dirty-mats-update-context
 * @summary Collects /Game/Materials assets needing shader recompilation, executes a batched FMaterialUpdateContext refresh, and logs queued jobs.
 * @topic CodeMode
 */
TArray<FAssetData> MaterialAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials"), MaterialAssets, true);

TArray<UMaterialInterface> DirtyMaterials;
int32 InspectedCount = 0;

for (int32 Index = 0; Index < MaterialAssets.Num(); ++Index)
{
	UMaterialInterface MatInterface = Cast<UMaterialInterface>(MaterialAssets[Index].GetAsset());
	if (MatInterface == nullptr)
	{
		continue;
	}

	InspectedCount += 1;
	if (MaterialAudit::NeedsShaderRecompile(MatInterface, EShaderPlatform::SP_PCD3D_SM6))
	{
		DirtyMaterials.Add(MatInterface);
	}
}

int32 QueuedJobsBefore = ShaderCompiler::GetQueueStats().NumRemainingJobs;
int32 RecompiledCount = 0;

if (DirtyMaterials.Num() > 0)
{
	RecompiledCount = MaterialAudit::BatchRecompileWithUpdateContext(DirtyMaterials);
}

int32 QueuedJobsAfter = ShaderCompiler::GetQueueStats().NumRemainingJobs;
int32 NewlyQueuedJobs = FMath::Max(0, QueuedJobsAfter - QueuedJobsBefore);

FJsonArray RecompiledPaths;
for (int32 Index = 0; Index < DirtyMaterials.Num(); ++Index)
{
	RecompiledPaths.AddString(DirtyMaterials[Index].GetPathName());
}

FJsonObject Report;
Report.SetNumberField("inspectedMaterials", InspectedCount);
Report.SetNumberField("dirtyMaterialsFound", DirtyMaterials.Num());
Report.SetNumberField("batchedRecompileCount", RecompiledCount);
Report.SetNumberField("newlyQueuedShaderJobs", NewlyQueuedJobs);
Report.SetArrayField("recompiledMaterialPaths", RecompiledPaths);

UE_LOGFMT(LogAngelscript, Log, "Batch-recompiled {} dirty materials in one FMaterialUpdateContext ({} new shader jobs queued).", RecompiledCount, NewlyQueuedJobs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

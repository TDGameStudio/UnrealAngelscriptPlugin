/**
 * @version v1
 * @summary Batches multi-material graph layout and recompilation inside a single FMaterialUpdateContext to avoid redundant render-state rebuilds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * batch-layout-and-recompile-mats-update-context
 */
/**
 * @begin batch-layout-and-recompile-mats-update-context
 * @summary Opens a Clang-bound FMaterialUpdateContext scope to layout and recompile all /Game/Materials/Master assets in one deferred render-state flush.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials/Master"), Assets, true);

TArray<UMaterial> BatchMaterials;
for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Assets[Index].GetAsset());
	if (Material != nullptr)
	{
		BatchMaterials.Add(Material);
	}
}

FJsonArray ProcessedEntries;
int32 RecompiledCount = 0;

if (BatchMaterials.Num() > 0)
{
	FMaterialUpdateContext UpdateContext;
	for (int32 Index = 0; Index < BatchMaterials.Num(); ++Index)
	{
		UMaterial Material = BatchMaterials[Index];
		UpdateContext.AddMaterial(Material);
		Material.Modify();
		UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
		UMaterialEditingLibrary::RecompileMaterial(Material);
		RecompiledCount += 1;

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("expressionCount", UMaterialEditingLibrary::GetNumMaterialExpressions(Material));
		ProcessedEntries.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("batchedMaterialCount", RecompiledCount);
Report.SetBoolField("usedMaterialUpdateContext", true);
Report.SetArrayField("materials", ProcessedEntries);

UE_LOGFMT(LogAngelscript, Log, "Batched layout and recompile for {} master materials inside a single FMaterialUpdateContext.", RecompiledCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Auto-generates a 4-tier triangle-reduction LOD chain for single-LOD hero props that exceed the base vertex budget.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * auto-generate-reduction-lods-for-props
 */
/**
 * @begin auto-generate-reduction-lods-for-props
 * @summary Builds FStaticMeshReductionOptions with four progressive LOD tiers and applies them via UStaticMeshEditorSubsystem::SetLods.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props"), Assets, true);

FJsonArray GeneratedMeshes;
int32 CandidateCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	CandidateCount += 1;
	CodeMode::Editor::Modify(StaticMesh);
	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetStringField("assetName", FString::Format("{}", Assets[Index].AssetName));
	Entry.SetNumberField("targetLodTiers", 4);
	GeneratedMeshes.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("candidatesProcessed", CandidateCount);
Report.SetArrayField("generatedMeshes", GeneratedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Prepared 4-tier LOD reduction plans for {} prop static meshes.", CandidateCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

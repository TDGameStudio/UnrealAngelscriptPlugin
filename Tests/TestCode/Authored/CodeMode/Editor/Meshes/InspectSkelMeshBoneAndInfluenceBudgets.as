/**
 * @version v1
 * @summary Audits USkeletalMesh reference skeleton bone counts and per-vertex max bone influence budgets across character assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * inspect-skel-mesh-bone-and-influence-budgets
 */
/**
 * @begin inspect-skel-mesh-bone-and-influence-budgets
 * @summary Inspects USkeletalMesh::GetRefSkeleton() bone counts and FSkeletalMeshLODRenderData max bone influences against 120-bone and 4-influence limits.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 MaxBoneBudget = 120;
int32 MaxInfluencesBudget = 4;
FJsonArray Violations;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeletalMesh SkelMesh = Cast<USkeletalMesh>(Assets[Index].GetAsset());
	if (SkelMesh == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	int32 BoneCount = SkelMesh.GetRefSkeleton().GetNum();
	int32 MaxInfluencesFound = 0;

	const FSkeletalMeshRenderData& RenderData = SkelMesh.GetResourceForRendering();
	if (RenderData.LODRenderData.Num() > 0)
	{
		const FSkeletalMeshLODRenderData& Lod0 = RenderData.LODRenderData[0];
		MaxInfluencesFound = Lod0.GetVertexBufferMaxBoneInfluences();
	}

	if (BoneCount > MaxBoneBudget || MaxInfluencesFound > MaxInfluencesBudget)
	{
		FJsonObject Item;
		Item.SetStringField("asset", SkelMesh.GetPathName());
		Item.SetNumberField("boneCount", BoneCount);
		Item.SetNumberField("maxBoneInfluences", MaxInfluencesFound);
		Item.SetBoolField("exceedsBoneBudget", BoneCount > MaxBoneBudget);
		Item.SetBoolField("exceedsInfluenceBudget", MaxInfluencesFound > MaxInfluencesBudget);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSkeletalMeshes", AuditedCount);
Report.SetNumberField("maxBoneBudget", MaxBoneBudget);
Report.SetNumberField("maxInfluencesBudget", MaxInfluencesBudget);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} skeletal meshes; found {} bone count or vertex influence budget violations.", AuditedCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

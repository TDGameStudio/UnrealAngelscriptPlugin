/**
 * @version v1
 * @summary Audits skeletal mesh LOD active bone counts and maximum vertex bone influences against mobile and console skinning budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-skeletal-mesh-lod-bone-influence-budgets
 */
/**
 * @begin check-skeletal-mesh-lod-bone-influence-budgets
 * @summary Inspects FSkeletalMeshRenderData LOD sections on USkeletalMesh assets to flag excessive active bones or >4 bone influences on lower LODs.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 MaxActiveBonesLOD0 = 120;
int32 MaxActiveBonesLowLOD = 55;
int32 MaxInfluencesLowLOD = 4;

int32 ScannedMeshes = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeletalMesh SkelMesh = Cast<USkeletalMesh>(Assets[Index].GetAsset());
	if (SkelMesh == nullptr)
	{
		continue;
	}

	ScannedMeshes += 1;
	int32 LodCount = SkelMesh.GetLODNum();

	for (int32 LodIdx = 0; LodIdx < LodCount; ++LodIdx)
	{
		int32 ActiveBones = AnimAudit::GetSkeletalMeshLodActiveBoneCount(SkelMesh, LodIdx);
		int32 MaxInfluences = AnimAudit::GetSkeletalMeshLodMaxBoneInfluences(SkelMesh, LodIdx);

		int32 BoneBudget = (LodIdx == 0) ? MaxActiveBonesLOD0 : MaxActiveBonesLowLOD;
		bool bTooManyBones = ActiveBones > BoneBudget;
		bool bTooManyInfluences = (LodIdx >= 2) && (MaxInfluences > MaxInfluencesLowLOD);

		if (bTooManyBones || bTooManyInfluences)
		{
			FJsonObject Entry;
			Entry.SetStringField("skeletalMesh", SkelMesh.GetPathName());
			Entry.SetNumberField("lodIndex", LodIdx);
			Entry.SetNumberField("activeBones", ActiveBones);
			Entry.SetNumberField("boneBudget", BoneBudget);
			Entry.SetNumberField("maxInfluences", MaxInfluences);
			Entry.SetBoolField("overBoneBudget", bTooManyBones);
			Entry.SetBoolField("overInfluenceBudget", bTooManyInfluences);
			Violations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSkeletalMeshes", ScannedMeshes);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited LOD skinning budgets across {} skeletal meshes; found {} LOD violations.", ScannedMeshes, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

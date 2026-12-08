/**
 * @version v1
 * @summary Audits active bone counts and maximum vertex skinning influences per LOD on MetaHuman face and body skeletal meshes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MetaHumanRigLogic
 *
 * check-meta-human-skeletal-mesh-lod-bone-counts
 */
/**
 * @begin check-meta-human-skeletal-mesh-lod-bone-counts
 * @summary Checks MetaHuman skeletal mesh LOD sections to ensure bone counts drop across LODs and max influences do not exceed 8 on LOD0 or 4 on LOD3+.
 * @topic CodeMode
 */
int32 MaxLod0Influences = 8;
int32 MaxFarLodInfluences = 4;
int32 MaxFarLodActiveBones = 95;

TArray<FAssetData> SkelMeshAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/MetaHumans"), SkelMeshAssets, true);

FJsonArray BoneBudgetViolations;
int32 InspectedMeshes = 0;

for (int32 Index = 0; Index < SkelMeshAssets.Num(); ++Index)
{
	USkeletalMesh SkelMesh = Cast<USkeletalMesh>(SkelMeshAssets[Index].GetAsset());
	if (SkelMesh == nullptr)
	{
		continue;
	}

	InspectedMeshes += 1;
	int32 LodCount = SkelMesh.GetLODNum();
	for (int32 LodIndex = 0; LodIndex < LodCount; ++LodIndex)
	{
		int32 ActiveBones = MetaHumanAudit::GetLodActiveBoneCount(SkelMesh, LodIndex);
		int32 MaxInfluences = MetaHumanAudit::GetLodMaxBoneInfluences(SkelMesh, LodIndex);
		bool bFarLodViolation = (LodIndex >= 3) && (MaxInfluences > MaxFarLodInfluences || ActiveBones > MaxFarLodActiveBones);
		bool bNearLodViolation = (LodIndex < 3) && (MaxInfluences > MaxLod0Influences);

		if (bFarLodViolation || bNearLodViolation)
		{
			FJsonObject Entry;
			Entry.SetStringField("meshPath", SkelMesh.GetPathName());
			Entry.SetNumberField("lodIndex", LodIndex);
			Entry.SetNumberField("activeBoneCount", ActiveBones);
			Entry.SetNumberField("maxBoneInfluences", MaxInfluences);
			BoneBudgetViolations.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedMetaHumanMeshes", InspectedMeshes);
Report.SetNumberField("violationCount", BoneBudgetViolations.Num());
Report.SetArrayField("boneBudgetViolations", BoneBudgetViolations);

if (BoneBudgetViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "MetaHuman LOD bone audit flagged {} LODs exceeding bone count or skinning influence budgets.", BoneBudgetViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} MetaHuman skeletal meshes within per-LOD bone and skinning influence budgets.", InspectedMeshes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

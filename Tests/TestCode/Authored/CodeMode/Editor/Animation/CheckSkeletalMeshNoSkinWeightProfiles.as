/**
 * @version v1
 * @summary Audits high-vertex skeletal meshes for missing LOD bone reduction lists and required skin weight profiles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-skeletal-mesh-no-skin-weight-profiles
 */
/**
 * @begin check-skeletal-mesh-no-skin-weight-profiles
 * @summary Checks USkeletalMesh LODInfo BonesToRemove and GetSkinWeightProfiles to ensure hero meshes strip finger and facial bones at distant LODs.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters/Heroes"), Assets, true);

int32 ScannedMeshes = 0;
FJsonArray NonCompliant;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeletalMesh SkelMesh = Cast<USkeletalMesh>(Assets[Index].GetAsset());
	if (SkelMesh == nullptr)
	{
		continue;
	}

	ScannedMeshes += 1;
	int32 LodCount = SkelMesh.GetLODNum();
	TArray<FSkinWeightProfileInfo> Profiles = SkelMesh.GetSkinWeightProfiles();

	bool bHasMobileProfile = false;
	for (int32 ProfIdx = 0; ProfIdx < Profiles.Num(); ++ProfIdx)
	{
		if (Profiles[ProfIdx].Name == FName("MobileReduced"))
		{
			bHasMobileProfile = true;
			break;
		}
	}

	int32 RemovedBonesOnLastLod = 0;
	if (LodCount > 1)
	{
		FSkeletalMeshLODInfo LastLodInfo = SkelMesh.GetLODInfo(LodCount - 1);
		RemovedBonesOnLastLod = LastLodInfo.BonesToRemove.Num();
	}

	if (!bHasMobileProfile || LodCount < 3 || RemovedBonesOnLastLod == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("skeletalMesh", SkelMesh.GetPathName());
		Entry.SetNumberField("lodCount", LodCount);
		Entry.SetBoolField("hasMobileProfile", bHasMobileProfile);
		Entry.SetNumberField("removedBonesOnLastLod", RemovedBonesOnLastLod);
		NonCompliant.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Hero mesh {} lacks mobile skin profile or distant LOD bone stripping.", SkelMesh.GetName());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedHeroMeshes", ScannedMeshes);
Report.SetNumberField("nonCompliantCount", NonCompliant.Num());
Report.SetArrayField("nonCompliant", NonCompliant);

UE_LOGFMT(LogAngelscript, Log, "Checked {} hero skeletal meshes for skin weight profiles and LOD bone stripping; {} flagged.", ScannedMeshes, NonCompliant.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

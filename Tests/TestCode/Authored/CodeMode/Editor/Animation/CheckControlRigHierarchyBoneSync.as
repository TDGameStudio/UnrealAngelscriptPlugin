/**
 * @version v1
 * @summary Compares Control Rig URigHierarchy bones against the preview SkeletalMesh reference skeleton to detect hierarchy drift.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-control-rig-hierarchy-bone-sync
 */
/**
 * @begin check-control-rig-hierarchy-bone-sync
 * @summary Cross-checks ERigElementType::Bone entries in UControlRigBlueprint against USkeletalMesh FReferenceSkeleton to flag missing or stale bones.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedRigs = 0;
FJsonArray DriftedRigs;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UControlRigBlueprint RigBp = Cast<UControlRigBlueprint>(Assets[Index].GetAsset());
	if (RigBp == nullptr)
	{
		continue;
	}

	URigHierarchy Hierarchy = RigBp.GetHierarchy();
	USkeletalMesh PreviewMesh = RigBp.GetPreviewMesh();
	if (Hierarchy == nullptr || PreviewMesh == nullptr)
	{
		continue;
	}

	ScannedRigs += 1;
	FReferenceSkeleton RefSkel = PreviewMesh.GetRefSkeleton();
	TArray<FRigElementKey> RigBones = Hierarchy.GetKeysByType(ERigElementType::Bone);

	FJsonArray StaleRigBones;
	TMap<FName, bool> RigBoneSet;
	for (int32 BIdx = 0; BIdx < RigBones.Num(); ++BIdx)
	{
		FName BoneName = RigBones[BIdx].Name;
		RigBoneSet.Add(BoneName, true);
		if (RefSkel.FindBoneIndex(BoneName) == INDEX_NONE)
		{
			StaleRigBones.AddString(FString::Format("{}", BoneName));
		}
	}

	FJsonArray MissingSkelBones;
	int32 RefCount = RefSkel.GetRawBoneNum();
	for (int32 RIdx = 0; RIdx < RefCount; ++RIdx)
	{
		FName RefBone = RefSkel.GetBoneName(RIdx);
		bool bPresent = false;
		if (!RigBoneSet.Find(RefBone, bPresent))
		{
			MissingSkelBones.AddString(FString::Format("{}", RefBone));
		}
	}

	if (StaleRigBones.Num() > 0 || MissingSkelBones.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("controlRig", RigBp.GetPathName());
		Entry.SetStringField("previewMesh", PreviewMesh.GetPathName());
		Entry.SetArrayField("staleRigBones", StaleRigBones);
		Entry.SetArrayField("missingSkelBones", MissingSkelBones);
		DriftedRigs.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Control Rig {} drifted from {}: stale={}, missing={}.", RigBp.GetName(), PreviewMesh.GetName(), StaleRigBones.Num(), MissingSkelBones.Num());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedControlRigs", ScannedRigs);
Report.SetNumberField("driftedRigCount", DriftedRigs.Num());
Report.SetArrayField("driftedRigs", DriftedRigs);

UE_LOGFMT(LogAngelscript, Log, "Checked hierarchy bone sync on {} Control Rigs; found {} drifted rigs.", ScannedRigs, DriftedRigs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

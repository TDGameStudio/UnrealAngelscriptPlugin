/**
 * @version v1
 * @summary Audits bone translation retargeting modes on character skeletons to catch misconfigured root, pelvis, and limb retargeting.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-bone-translation-retargeting-modes
 */
/**
 * @begin check-bone-translation-retargeting-modes
 * @summary Inspects EBoneTranslationRetargetingMode per bone in FReferenceSkeleton so root/IK bones use Animation, pelvis uses AnimationScaled, and limbs use Skeleton.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedSkeletons = 0;
FJsonArray Mismatches;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeleton Skeleton = Cast<USkeleton>(Assets[Index].GetAsset());
	if (Skeleton == nullptr)
	{
		continue;
	}

	ScannedSkeletons += 1;
	FReferenceSkeleton RefSkel = Skeleton.GetReferenceSkeleton();
	int32 BoneCount = RefSkel.GetRawBoneNum();

	for (int32 BoneIdx = 0; BoneIdx < BoneCount; ++BoneIdx)
	{
		FName BoneName = RefSkel.GetBoneName(BoneIdx);
		FString NameStr = FString::Format("{}", BoneName).ToLower();
		EBoneTranslationRetargetingMode ActualMode = Skeleton.GetBoneTranslationRetargetingMode(BoneIdx);
		EBoneTranslationRetargetingMode ExpectedMode = EBoneTranslationRetargetingMode::Skeleton;

		if (BoneIdx == 0 || NameStr.StartsWith("ik_") || NameStr.Contains("weapon"))
		{
			ExpectedMode = EBoneTranslationRetargetingMode::Animation;
		}
		else if (NameStr == "pelvis" || NameStr == "hips")
		{
			ExpectedMode = EBoneTranslationRetargetingMode::AnimationScaled;
		}

		if (ActualMode != ExpectedMode)
		{
			FJsonObject Issue;
			Issue.SetStringField("skeleton", Skeleton.GetPathName());
			Issue.SetStringField("bone", FString::Format("{}", BoneName));
			Issue.SetNumberField("actualMode", int32(ActualMode));
			Issue.SetNumberField("expectedMode", int32(ExpectedMode));
			Mismatches.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSkeletons", ScannedSkeletons);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "Audited translation retargeting modes across {} skeletons; detected {} mismatched bones.", ScannedSkeletons, Mismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Validates virtual bone chains on skeletons for valid source/target bones and consistent naming conventions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-virtual-bone-chain-validity
 */
/**
 * @begin check-virtual-bone-chain-validity
 * @summary Inspects USkeleton virtual bones against FReferenceSkeleton to detect broken endpoints, identical source/target bones, or missing VB_ prefixes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedSkeletons = 0;
int32 TotalVirtualBones = 0;
FJsonArray InvalidVirtualBones;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeleton Skeleton = Cast<USkeleton>(Assets[Index].GetAsset());
	if (Skeleton == nullptr)
	{
		continue;
	}

	ScannedSkeletons += 1;
	FReferenceSkeleton RefSkel = Skeleton.GetReferenceSkeleton();
	TArray<FVirtualBone> VirtualBones = Skeleton.GetVirtualBones();
	TotalVirtualBones += VirtualBones.Num();

	for (int32 VbIdx = 0; VbIdx < VirtualBones.Num(); ++VbIdx)
	{
		FVirtualBone Vb = VirtualBones[VbIdx];
		int32 SourceIdx = RefSkel.FindBoneIndex(Vb.SourceBoneName);
		int32 TargetIdx = RefSkel.FindBoneIndex(Vb.TargetBoneName);
		FString VbNameStr = FString::Format("{}", Vb.VirtualBoneName);

		bool bBadSource = (SourceIdx == INDEX_NONE);
		bool bBadTarget = (TargetIdx == INDEX_NONE);
		bool bSameBone = (Vb.SourceBoneName == Vb.TargetBoneName);
		bool bBadPrefix = !VbNameStr.StartsWith("VB_");

		if (bBadSource || bBadTarget || bSameBone || bBadPrefix)
		{
			FJsonObject Issue;
			Issue.SetStringField("skeleton", Skeleton.GetPathName());
			Issue.SetStringField("virtualBone", VbNameStr);
			Issue.SetStringField("sourceBone", FString::Format("{}", Vb.SourceBoneName));
			Issue.SetStringField("targetBone", FString::Format("{}", Vb.TargetBoneName));
			Issue.SetBoolField("missingSource", bBadSource);
			Issue.SetBoolField("missingTarget", bBadTarget);
			Issue.SetBoolField("identicalEndpoints", bSameBone);
			Issue.SetBoolField("missingPrefix", bBadPrefix);
			InvalidVirtualBones.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSkeletons", ScannedSkeletons);
Report.SetNumberField("totalVirtualBones", TotalVirtualBones);
Report.SetNumberField("invalidCount", InvalidVirtualBones.Num());
Report.SetArrayField("invalidVirtualBones", InvalidVirtualBones);

UE_LOGFMT(LogAngelscript, Log, "Validated {} virtual bones across {} skeletons; found {} invalid definitions.", TotalVirtualBones, ScannedSkeletons, InvalidVirtualBones.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

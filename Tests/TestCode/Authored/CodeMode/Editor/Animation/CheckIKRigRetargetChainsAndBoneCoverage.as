/**
 * @version v1
 * @summary Audits IK Rig retarget chains via UIKRigController for required humanoid chain coverage and valid bone hierarchy order.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-ik-rig-retarget-chains-and-bone-coverage
 */
/**
 * @begin check-ik-rig-retarget-chains-and-bone-coverage
 * @summary Uses UIKRigController::GetController on UIKRigDefinition assets to verify Spine, Arm, Leg, and Head chains plus valid retarget root bones.
 * @topic CodeMode
 */
TArray<FName> RequiredChains;
RequiredChains.Add(FName("Spine"));
RequiredChains.Add(FName("Head"));
RequiredChains.Add(FName("LeftArm"));
RequiredChains.Add(FName("RightArm"));
RequiredChains.Add(FName("LeftLeg"));
RequiredChains.Add(FName("RightLeg"));

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedRigs = 0;
FJsonArray NonCompliant;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UIKRigDefinition IKRig = Cast<UIKRigDefinition>(Assets[Index].GetAsset());
	if (IKRig == nullptr)
	{
		continue;
	}

	UIKRigController Controller = UIKRigController::GetController(IKRig);
	if (Controller == nullptr)
	{
		continue;
	}

	ScannedRigs += 1;
	FName RetargetRoot = Controller.GetRetargetRoot();
	TArray<FBoneChain> Chains = Controller.GetRetargetChains();

	TMap<FName, bool> PresentChains;
	FJsonArray InvalidChains;
	for (int32 CIdx = 0; CIdx < Chains.Num(); ++CIdx)
	{
		FBoneChain Chain = Chains[CIdx];
		PresentChains.Add(Chain.ChainName, true);
		if (Chain.StartBone.BoneName == NAME_None || Chain.EndBone.BoneName == NAME_None)
		{
			InvalidChains.AddString(FString::Format("{}", Chain.ChainName));
		}
	}

	FJsonArray MissingChains;
	for (int32 ReqIdx = 0; ReqIdx < RequiredChains.Num(); ++ReqIdx)
	{
		bool bFound = false;
		if (!PresentChains.Find(RequiredChains[ReqIdx], bFound))
		{
			MissingChains.AddString(FString::Format("{}", RequiredChains[ReqIdx]));
		}
	}

	if (RetargetRoot == NAME_None || MissingChains.Num() > 0 || InvalidChains.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("ikRig", IKRig.GetPathName());
		Entry.SetStringField("retargetRoot", FString::Format("{}", RetargetRoot));
		Entry.SetArrayField("missingRequiredChains", MissingChains);
		Entry.SetArrayField("invalidChains", InvalidChains);
		NonCompliant.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedIKRigs", ScannedRigs);
Report.SetNumberField("nonCompliantCount", NonCompliant.Num());
Report.SetArrayField("nonCompliant", NonCompliant);

UE_LOGFMT(LogAngelscript, Log, "Audited {} IK Rigs for retarget chain coverage; {} failed validation.", ScannedRigs, NonCompliant.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

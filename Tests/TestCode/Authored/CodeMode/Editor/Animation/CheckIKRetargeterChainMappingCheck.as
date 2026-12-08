/**
 * @version v1
 * @summary Audits IK Retargeter assets via UIKRetargeterController for missing source/target IK Rigs and unmapped target chains.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-ik-retargeter-chain-mapping-check
 */
/**
 * @begin check-ik-retargeter-chain-mapping-check
 * @summary Inspects UIKRetargeter source and target UIKRigDefinition links and verifies every target retarget chain maps to a valid source chain.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedRetargeters = 0;
FJsonArray IncompleteRetargeters;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UIKRetargeter Retargeter = Cast<UIKRetargeter>(Assets[Index].GetAsset());
	if (Retargeter == nullptr)
	{
		continue;
	}

	UIKRetargeterController Controller = UIKRetargeterController::GetController(Retargeter);
	if (Controller == nullptr)
	{
		continue;
	}

	ScannedRetargeters += 1;
	UIKRigDefinition SourceRig = Controller.GetIKRig(ERetargetSourceOrTarget::Source);
	UIKRigDefinition TargetRig = Controller.GetIKRig(ERetargetSourceOrTarget::Target);

	if (SourceRig == nullptr || TargetRig == nullptr)
	{
		FJsonObject Entry;
		Entry.SetStringField("retargeter", Retargeter.GetPathName());
		Entry.SetBoolField("missingSourceRig", SourceRig == nullptr);
		Entry.SetBoolField("missingTargetRig", TargetRig == nullptr);
		IncompleteRetargeters.AddObject(Entry);
		continue;
	}

	TArray<URetargetChainSettings> ChainSettings = Controller.GetAllChainSettings();
	FJsonArray UnmappedTargetChains;

	for (int32 CIdx = 0; CIdx < ChainSettings.Num(); ++CIdx)
	{
		URetargetChainSettings Setting = ChainSettings[CIdx];
		if (Setting == nullptr)
		{
			continue;
		}

		FName MappedSource = Controller.GetSourceChain(Setting.TargetChain);
		if (MappedSource == NAME_None)
		{
			UnmappedTargetChains.AddString(FString::Format("{}", Setting.TargetChain));
		}
	}

	if (UnmappedTargetChains.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("retargeter", Retargeter.GetPathName());
		Entry.SetStringField("sourceRig", SourceRig.GetPathName());
		Entry.SetStringField("targetRig", TargetRig.GetPathName());
		Entry.SetNumberField("totalTargetChains", ChainSettings.Num());
		Entry.SetArrayField("unmappedTargetChains", UnmappedTargetChains);
		IncompleteRetargeters.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "IK Retargeter {} has {} unmapped target chains.", Retargeter.GetName(), UnmappedTargetChains.Num());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedRetargeters", ScannedRetargeters);
Report.SetNumberField("incompleteCount", IncompleteRetargeters.Num());
Report.SetArrayField("incompleteRetargeters", IncompleteRetargeters);

UE_LOGFMT(LogAngelscript, Log, "Audited {} IK Retargeters; found {} with missing rigs or unmapped chains.", ScannedRetargeters, IncompleteRetargeters.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

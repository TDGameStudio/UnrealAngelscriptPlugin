/**
 * @version v1
 * @summary Audits IK Retargeter global settings and retarget pose bone rotation offsets for extreme corrective angles or disabled passes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-ik-retargeter-root-and-pose-offsets
 */
/**
 * @begin check-ik-retargeter-root-and-pose-offsets
 * @summary Uses UIKRetargeterController to inspect FRetargetGlobalSettings and flag target pose bone rotation offsets exceeding 45 degrees.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

float32 MaxAllowedOffsetDeg = 45.0;
int32 ScannedRetargeters = 0;
FJsonArray Findings;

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
	FRetargetGlobalSettings GlobalSettings = Controller.GetGlobalSettings();
	bool bPassesDisabled = !GlobalSettings.bEnableRoot || !GlobalSettings.bEnableFK;

	FName CurrentTargetPose = Controller.GetCurrentRetargetPoseName(ERetargetSourceOrTarget::Target);
	FIKRetargetPose TargetPose = Controller.GetCurrentRetargetPose(ERetargetSourceOrTarget::Target);

	FJsonArray ExtremeOffsets;
	for (auto& __Pair : TargetPose.BoneRotationOffsets)
	{
		auto BoneName = __Pair.Key;
		auto OffsetQuat = __Pair.Value;
		float32 AngleDeg = FMath::RadiansToDegrees(OffsetQuat.GetAngle());
		if (AngleDeg > MaxAllowedOffsetDeg)
		{
			FJsonObject BoneItem;
			BoneItem.SetStringField("bone", FString::Format("{}", BoneName));
			BoneItem.SetNumberField("angleDeg", AngleDeg);
			ExtremeOffsets.AddObject(BoneItem);
		}
	}

	if (bPassesDisabled || ExtremeOffsets.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("retargeter", Retargeter.GetPathName());
		Entry.SetStringField("targetPose", FString::Format("{}", CurrentTargetPose));
		Entry.SetBoolField("enableRoot", GlobalSettings.bEnableRoot);
		Entry.SetBoolField("enableFK", GlobalSettings.bEnableFK);
		Entry.SetBoolField("enableIK", GlobalSettings.bEnableIK);
		Entry.SetArrayField("extremeRotationOffsets", ExtremeOffsets);
		Findings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedRetargeters", ScannedRetargeters);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited global settings and retarget poses on {} IK Retargeters; flagged {} assets.", ScannedRetargeters, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

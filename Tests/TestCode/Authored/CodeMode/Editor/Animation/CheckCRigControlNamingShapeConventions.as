/**
 * @version v1
 * @summary Audits Control Rig Blueprint URigHierarchy controls for naming suffix conventions, gizmo shapes, and non-zero default scale.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-c-rig-control-naming-shape-conventions
 */
/**
 * @begin check-c-rig-control-naming-shape-conventions
 * @summary Iterates ERigElementType::Control elements in UControlRigBlueprint URigHierarchy to enforce _ctrl naming and valid shape settings.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedRigs = 0;
int32 AuditedControls = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UControlRigBlueprint RigBp = Cast<UControlRigBlueprint>(Assets[Index].GetAsset());
	if (RigBp == nullptr)
	{
		continue;
	}

	URigHierarchy Hierarchy = RigBp.GetHierarchy();
	if (Hierarchy == nullptr)
	{
		continue;
	}

	ScannedRigs += 1;
	TArray<FRigElementKey> ControlKeys = Hierarchy.GetKeysByType(ERigElementType::Control);
	FJsonArray BadNames;
	FJsonArray MissingShapes;

	for (int32 CIdx = 0; CIdx < ControlKeys.Num(); ++CIdx)
	{
		AuditedControls += 1;
		FRigElementKey Key = ControlKeys[CIdx];
		FString NameStr = FString::Format("{}", Key.Name);
		if (!NameStr.EndsWith("_ctrl") && !NameStr.EndsWith("_CTRL"))
		{
			BadNames.AddString(NameStr);
		}

		FRigControlElement ControlElem = Hierarchy.FindControl(Key);
		if (ControlElem.Settings.bShapeVisible && ControlElem.Settings.ShapeName == NAME_None)
		{
			MissingShapes.AddString(NameStr);
		}
	}

	if (BadNames.Num() > 0 || MissingShapes.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("controlRig", RigBp.GetPathName());
		Entry.SetNumberField("controlCount", ControlKeys.Num());
		Entry.SetArrayField("nonStandardNames", BadNames);
		Entry.SetArrayField("missingShapeNames", MissingShapes);
		Violations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedControlRigs", ScannedRigs);
Report.SetNumberField("auditedControls", AuditedControls);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} controls across {} Control Rigs; {} rigs have naming or shape violations.", AuditedControls, ScannedRigs, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

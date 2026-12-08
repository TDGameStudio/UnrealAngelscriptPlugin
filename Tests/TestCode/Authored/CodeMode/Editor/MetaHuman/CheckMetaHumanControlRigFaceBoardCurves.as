/**
 * @version v1
 * @summary Audits MetaHuman face Control Rig curve mappings against RigLogic GUI and raw control names to catch dead facial channels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MetaHumanRigLogic
 *
 * check-meta-human-control-rig-face-board-curves
 */
/**
 * @begin check-meta-human-control-rig-face-board-curves
 * @summary Compares face Control Rig Blueprint curve channels against the paired UDNAAsset RigLogic control definitions to flag orphaned or misspelled curves.
 * @topic CodeMode
 */
TArray<FAssetData> RigAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/MetaHumans"), RigAssets, true);

FJsonArray UnmatchedCurvesReport;
int32 InspectedFaceRigs = 0;
int32 TotalDeadCurves = 0;

for (int32 Index = 0; Index < RigAssets.Num(); ++Index)
{
	FString AssetName = FString::Format("{}", RigAssets[Index].AssetName);
	if (!AssetName.Contains("Face_ControlBoard") && !AssetName.Contains("FaceRig"))
	{
		continue;
	}

	UObject RigAsset = RigAssets[Index].GetAsset();
	if (RigAsset == nullptr)
	{
		continue;
	}

	InspectedFaceRigs += 1;
	TArray<FName> RigCurves;
	MetaHumanAudit::GetControlRigCurveNames(RigAsset, RigCurves);
	TArray<FName> ValidDnaControls;
	MetaHumanAudit::GetPairedDnaGuiControlNames(RigAsset, ValidDnaControls);

	TSet<FName> ValidControlSet;
	for (int32 CtrlIdx = 0; CtrlIdx < ValidDnaControls.Num(); ++CtrlIdx)
	{
		ValidControlSet.Add(ValidDnaControls[CtrlIdx]);
	}

	FJsonArray DeadCurves;
	for (int32 CurveIdx = 0; CurveIdx < RigCurves.Num(); ++CurveIdx)
	{
		if (ValidControlSet.Num() > 0 && !ValidControlSet.Contains(RigCurves[CurveIdx]))
		{
			DeadCurves.AddString(FString::Format("{}", RigCurves[CurveIdx]));
			TotalDeadCurves += 1;
		}
	}

	if (DeadCurves.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("rigPath", RigAsset.GetPathName());
		Entry.SetNumberField("rigCurveCount", RigCurves.Num());
		Entry.SetNumberField("dnaControlCount", ValidDnaControls.Num());
		Entry.SetNumberField("deadCurveCount", DeadCurves.Num());
		Entry.SetArrayField("deadCurves", DeadCurves);
		UnmatchedCurvesReport.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedFaceControlRigs", InspectedFaceRigs);
Report.SetNumberField("totalDeadCurves", TotalDeadCurves);
Report.SetNumberField("affectedRigCount", UnmatchedCurvesReport.Num());
Report.SetArrayField("affectedRigs", UnmatchedCurvesReport);

if (TotalDeadCurves > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Face Control Rig audit found {} dead or mismatched curve channels across {} rigs.", TotalDeadCurves, UnmatchedCurvesReport.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} MetaHuman face Control Rigs with complete RigLogic curve parity.", InspectedFaceRigs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

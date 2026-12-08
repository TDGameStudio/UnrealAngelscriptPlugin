/**
 * @version v1
 * @summary Audits Control Rig RigVM graph node counts and forward/backward solve event presence against real-time budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:BPGraph
 *
 * check-control-rig-graph-instruction-budget
 */
/**
 * @begin check-control-rig-graph-instruction-budget
 * @summary Inspects UControlRigBlueprint RigVM graphs to flag over-budget node counts and rigs missing a Backward Solve event for baking.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 MaxRigVmNodes = 350;
int32 ScannedRigs = 0;
FJsonArray FlaggedRigs;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UControlRigBlueprint RigBp = Cast<UControlRigBlueprint>(Assets[Index].GetAsset());
	if (RigBp == nullptr)
	{
		continue;
	}

	ScannedRigs += 1;
	int32 NodeCount = AnimAudit::GetControlRigGraphNodeCount(RigBp);
	bool bHasForwardSolve = AnimAudit::ControlRigHasEvent(RigBp, FName("Forwards Solve"));
	bool bHasBackwardSolve = AnimAudit::ControlRigHasEvent(RigBp, FName("Backwards Solve"));

	if (NodeCount > MaxRigVmNodes || !bHasForwardSolve || !bHasBackwardSolve)
	{
		FJsonObject Entry;
		Entry.SetStringField("controlRig", RigBp.GetPathName());
		Entry.SetNumberField("rigVmNodeCount", NodeCount);
		Entry.SetNumberField("nodeBudget", MaxRigVmNodes);
		Entry.SetBoolField("hasForwardSolve", bHasForwardSolve);
		Entry.SetBoolField("hasBackwardSolve", bHasBackwardSolve);
		FlaggedRigs.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedControlRigs", ScannedRigs);
Report.SetNumberField("maxRigVmNodes", MaxRigVmNodes);
Report.SetNumberField("flaggedCount", FlaggedRigs.Num());
Report.SetArrayField("flaggedRigs", FlaggedRigs);

UE_LOGFMT(LogAngelscript, Log, "Audited RigVM node budgets across {} Control Rigs; flagged {} assets.", ScannedRigs, FlaggedRigs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

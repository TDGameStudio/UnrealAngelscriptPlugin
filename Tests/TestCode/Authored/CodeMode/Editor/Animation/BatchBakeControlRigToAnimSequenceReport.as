/**
 * @version v1
 * @summary Validates Control Rig bake readiness across character rigs and emits a structured animation bake manifest.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:EditorWorkflow
 *
 * batch-bake-control-rig-to-anim-sequence-report
 */
/**
 * @begin batch-bake-control-rig-to-anim-sequence-report
 * @summary Verifies preview skeletal mesh, target skeleton, and Backwards Solve readiness on UControlRigBlueprint assets before batch baking sequences.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ReadyCount = 0;
int32 BlockedCount = 0;
FJsonArray BakeQueue;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UControlRigBlueprint RigBp = Cast<UControlRigBlueprint>(Assets[Index].GetAsset());
	if (RigBp == nullptr)
	{
		continue;
	}

	USkeletalMesh PreviewMesh = RigBp.GetPreviewMesh();
	USkeleton TargetSkeleton = (PreviewMesh != nullptr) ? PreviewMesh.GetSkeleton() : nullptr;
	bool bHasBackwardSolve = AnimAudit::ControlRigHasEvent(RigBp, FName("Backwards Solve"));
	bool bReady = (PreviewMesh != nullptr && TargetSkeleton != nullptr && bHasBackwardSolve);

	if (bReady)
	{
		ReadyCount += 1;
	}
	else
	{
		BlockedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("controlRig", RigBp.GetPathName());
	Entry.SetStringField("previewMesh", PreviewMesh != nullptr ? PreviewMesh.GetPathName() : "None");
	Entry.SetStringField("targetSkeleton", TargetSkeleton != nullptr ? TargetSkeleton.GetPathName() : "None");
	Entry.SetBoolField("hasBackwardSolve", bHasBackwardSolve);
	Entry.SetBoolField("readyToBake", bReady);
	BakeQueue.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("readyCount", ReadyCount);
Report.SetNumberField("blockedCount", BlockedCount);
Report.SetArrayField("bakeQueue", BakeQueue);

UE_LOGFMT(LogAngelscript, Log, "Evaluated Control Rig bake readiness: {} ready, {} blocked.", ReadyCount, BlockedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

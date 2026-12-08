/**
 * @version v1
 * @summary Audits expensive skeletal control, ControlRig, IK, and RigidBody AnimGraph nodes for missing LODThreshold culling.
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
 * check-abp-control-rig-and-look-at-cost
 */
/**
 * @begin check-abp-control-rig-and-look-at-cost
 * @summary Counts UAnimGraphNode_SkeletalControlBase and UAnimGraphNode_ControlRig nodes in UAnimBlueprint graphs and flags nodes with LODThreshold == INDEX_NONE.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedCount = 0;
FJsonArray UnculledNodes;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimBlueprint AnimBp = Cast<UAnimBlueprint>(Assets[Index].GetAsset());
	if (AnimBp == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	TArray<UEdGraphNode> AllNodes;
	BlueprintAudit::GetAllNodes(AnimBp, AllNodes);

	for (int32 NIdx = 0; NIdx < AllNodes.Num(); ++NIdx)
	{
		UAnimGraphNode_SkeletalControlBase SkelCtrl = Cast<UAnimGraphNode_SkeletalControlBase>(AllNodes[NIdx]);
		if (SkelCtrl == nullptr)
		{
			continue;
		}

		int32 LodThreshold = AnimAudit::GetSkeletalControlLodThreshold(SkelCtrl);
		if (LodThreshold == INDEX_NONE || LodThreshold > 2)
		{
			FJsonObject Entry;
			Entry.SetStringField("animBlueprint", AnimBp.GetPathName());
			Entry.SetStringField("nodeClass", SkelCtrl.GetClass().GetName());
			Entry.SetStringField("nodeTitle", SkelCtrl.GetNodeTitle(ENodeTitleType::ListView).ToString());
			Entry.SetNumberField("lodThreshold", LodThreshold);
			UnculledNodes.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAnimBlueprints", ScannedCount);
Report.SetNumberField("unculledControlNodeCount", UnculledNodes.Num());
Report.SetArrayField("unculledNodes", UnculledNodes);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} AnimBlueprints; found {} expensive skeletal control nodes lacking LOD culling.", ScannedCount, UnculledNodes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Detects WhileLoop macro instances and backward exec-pin cycles where loop conditions appear invariant.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * detect-infinite-loop-risk-in-while-nodes
 */
/**
 * @begin detect-infinite-loop-risk-in-while-nodes
 * @summary Audits WhileLoop macro instances in Blueprint graphs to flag loops whose condition inputs lack any mutation node inside the loop body.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

FJsonArray RiskyLoops;
int32 AuditedBlueprints = 0;
int32 TotalWhileLoops = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintNodeInfo> Nodes = BlueprintAudit::GetAllNodes(PackagePath);

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		if (Node.NodeClass != "K2Node_MacroInstance" || Node.MacroName != "WhileLoop")
		{
			continue;
		}

		TotalWhileLoops += 1;
		bool bConditionConstant = BlueprintAudit::IsPinLiteralOrConstant(PackagePath, Node.NodeGuid, "Condition");
		bool bHasBodyMutation = BlueprintAudit::LoopBodyMutatesConditionSource(PackagePath, Node.NodeGuid);

		if (bConditionConstant || !bHasBodyMutation)
		{
			FJsonObject Finding;
			Finding.SetStringField("package", PackagePath);
			Finding.SetStringField("graph", Node.GraphName);
			Finding.SetStringField("nodeGuid", Node.NodeGuid);
			Finding.SetBoolField("constantCondition", bConditionConstant);
			Finding.SetBoolField("bodyMutatesCondition", bHasBodyMutation);
			RiskyLoops.AddObject(Finding);
			UE_LOGFMT(LogAngelscript, Warning, "Potential infinite WhileLoop detected in {} ({}).", PackagePath, Node.GraphName);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("totalWhileLoops", TotalWhileLoops);
Report.SetNumberField("riskyLoopCount", RiskyLoops.Num());
Report.SetArrayField("riskyLoops", RiskyLoops);

UE_LOGFMT(LogAngelscript, Log, "Audited {} WhileLoop nodes across {} Blueprints; flagged {} infinite-loop risks.", TotalWhileLoops, AuditedBlueprints, RiskyLoops.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

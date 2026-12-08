/**
 * @version v1
 * @summary Detects orphan impure K2Nodes with disconnected incoming execution pins across Blueprint EventGraphs and Functions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * detect-orphan-and-unconnected-exec-nodes
 */
/**
 * @begin detect-orphan-and-unconnected-exec-nodes
 * @summary Scans Blueprint graphs for non-entry impure K2Nodes whose input exec pin has zero links, identifying dead code islands.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Blueprints"), BlueprintAssets, true);

FJsonArray DeadIslands;
int32 AuditedBlueprints = 0;
int32 TotalOrphanExecNodes = 0;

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

	int32 OrphanCountInBp = 0;
	FJsonArray SampleNodes;

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		if (Node.bIsPure || Node.bIsEntryNode || Node.bIsCommentNode)
		{
			continue;
		}

		if (Node.bHasExecInputPin && !Node.bHasActiveExecInput)
		{
			OrphanCountInBp += 1;
			TotalOrphanExecNodes += 1;
			if (SampleNodes.Num() < 10)
			{
				FJsonObject Sample;
				Sample.SetStringField("graph", Node.GraphName);
				Sample.SetStringField("nodeClass", Node.NodeClass);
				Sample.SetStringField("nodeTitle", Node.NodeTitle);
				SampleNodes.AddObject(Sample);
			}
		}
	}

	if (OrphanCountInBp > 0)
	{
		FJsonObject BpObj;
		BpObj.SetStringField("package", PackagePath);
		BpObj.SetNumberField("orphanExecNodeCount", OrphanCountInBp);
		BpObj.SetArrayField("sampleNodes", SampleNodes);
		DeadIslands.AddObject(BpObj);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("blueprintsWithOrphans", DeadIslands.Num());
Report.SetNumberField("totalOrphanExecNodes", TotalOrphanExecNodes);
Report.SetArrayField("blueprints", DeadIslands);

UE_LOGFMT(LogAngelscript, Log, "Found {} orphan unconnected exec nodes across {} of {} Blueprints.", TotalOrphanExecNodes, DeadIslands.Num(), AuditedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

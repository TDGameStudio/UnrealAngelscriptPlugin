/**
 * @version v1
 * @summary Walks UBehaviorTree editor graphs to detect disconnected or orphan nodes unreachable from the Root node.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-orphan-and-disconnected-nodes
 */
/**
 * @begin check-bt-orphan-and-disconnected-nodes
 * @summary Traverses UBehaviorTree::BTGraph from UBehaviorTreeGraphNode_Root and flags unlinked task, composite, decorator, or service nodes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray FlaggedTrees;
int32 ScannedTrees = 0;
int32 TotalOrphanNodes = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("BehaviorTree"))
	{
		continue;
	}

	UBehaviorTree Tree = Cast<UBehaviorTree>(Assets[Index].GetAsset());
	if (Tree == nullptr)
	{
		continue;
	}

	ScannedTrees += 1;
	TArray<FString> GraphNodeIds;
	TArray<FString> GraphNodeClasses;
	TArray<bool> ReachableFromRoot;
	BehaviorTreeAudit::InspectGraphReachability(Tree, GraphNodeIds, GraphNodeClasses, ReachableFromRoot);

	FJsonArray OrphanEntries;
	for (int32 NodeIdx = 0; NodeIdx < GraphNodeIds.Num(); ++NodeIdx)
	{
		if (NodeIdx < ReachableFromRoot.Num() && !ReachableFromRoot[NodeIdx])
		{
			TotalOrphanNodes += 1;
			FJsonObject NodeItem;
			NodeItem.SetStringField("nodeId", GraphNodeIds[NodeIdx]);
			NodeItem.SetStringField("nodeClass", NodeIdx < GraphNodeClasses.Num() ? GraphNodeClasses[NodeIdx] : "Unknown");
			OrphanEntries.AddObject(NodeItem);
		}
	}

	if (OrphanEntries.Num() > 0)
	{
		FJsonObject TreeReport;
		TreeReport.SetStringField("assetPath", Tree.GetPathName());
		TreeReport.SetNumberField("totalGraphNodes", GraphNodeIds.Num());
		TreeReport.SetNumberField("orphanNodeCount", OrphanEntries.Num());
		TreeReport.SetArrayField("orphanNodes", OrphanEntries);
		FlaggedTrees.AddObject(TreeReport);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBehaviorTrees", ScannedTrees);
Report.SetNumberField("flaggedTreeCount", FlaggedTrees.Num());
Report.SetNumberField("totalOrphanNodes", TotalOrphanNodes);
Report.SetArrayField("flaggedTrees", FlaggedTrees);

if (TotalOrphanNodes > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} disconnected or orphan graph nodes across {} of {} BehaviorTrees.", TotalOrphanNodes, FlaggedTrees.Num(), ScannedTrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} BehaviorTrees have zero disconnected or orphan graph nodes.", ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

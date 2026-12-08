/**
 * @version v1
 * @summary Builds a flat adjacency graph of UBTTask_RunBehavior subtree references and detects circular UBehaviorTree dependencies via iterative 3-color DFS.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-subtree-cycle-detection
 */
/**
 * @begin check-bt-subtree-cycle-detection
 * @summary Scans all UBehaviorTree assets for UBTTask_RunBehavior links and runs non-recursive 3-color cycle detection using flat head/next edge arrays.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TArray<FString> NodePaths;
TMap<FString, int32> PathToNodeId;
TArray<int32> EdgeHead;
TArray<int32> EdgeTo;
TArray<int32> EdgeNext;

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

	FString SrcPath = Tree.GetPathName();
	int32 SrcId = -1;
	if (!PathToNodeId.Find(SrcPath, SrcId))
	{
		SrcId = NodePaths.Num();
		NodePaths.Add(SrcPath);
		PathToNodeId.Add(SrcPath, SrcId);
		EdgeHead.Add(-1);
	}

	TArray<UBehaviorTree> Subtrees;
	BehaviorTreeAudit::GetDirectRunBehaviorSubtrees(Tree, Subtrees);
	for (int32 SubIdx = 0; SubIdx < Subtrees.Num(); ++SubIdx)
	{
		if (Subtrees[SubIdx] == nullptr)
		{
			continue;
		}

		FString DstPath = Subtrees[SubIdx].GetPathName();
		int32 DstId = -1;
		if (!PathToNodeId.Find(DstPath, DstId))
		{
			DstId = NodePaths.Num();
			NodePaths.Add(DstPath);
			PathToNodeId.Add(DstPath, DstId);
			EdgeHead.Add(-1);
		}

		int32 EdgeIndex = EdgeTo.Num();
		EdgeTo.Add(DstId);
		EdgeNext.Add(EdgeHead[SrcId]);
		EdgeHead[SrcId] = EdgeIndex;
	}
}

TArray<int32> Color;
Color.SetNum(NodePaths.Num());
for (int32 I = 0; I < Color.Num(); ++I)
{
	Color[I] = 0;
}

FJsonArray DetectedCycles;
for (int32 Start = 0; Start < NodePaths.Num(); ++Start)
{
	if (Color[Start] != 0)
	{
		continue;
	}

	TArray<int32> StackNode;
	TArray<int32> StackEdge;
	StackNode.Add(Start);
	StackEdge.Add(EdgeHead[Start]);
	Color[Start] = 1;

	while (StackNode.Num() > 0)
	{
		int32 Top = StackNode.Num() - 1;
		int32 U = StackNode[Top];
		int32 E = StackEdge[Top];

		if (E == -1)
		{
			Color[U] = 2;
			StackNode.RemoveAt(Top);
			StackEdge.RemoveAt(Top);
			continue;
		}

		StackEdge[Top] = EdgeNext[E];
		int32 V = EdgeTo[E];

		if (Color[V] == 1)
		{
			FJsonObject CycleEntry;
			CycleEntry.SetStringField("fromBehaviorTree", NodePaths[U]);
			CycleEntry.SetStringField("backEdgeTarget", NodePaths[V]);
			DetectedCycles.AddObject(CycleEntry);
		}
		else if (Color[V] == 0)
		{
			Color[V] = 1;
			StackNode.Add(V);
			StackEdge.Add(EdgeHead[V]);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("behaviorTreeCount", NodePaths.Num());
Report.SetNumberField("subtreeEdgeCount", EdgeTo.Num());
Report.SetNumberField("cycleCount", DetectedCycles.Num());
Report.SetArrayField("cycles", DetectedCycles);

if (DetectedCycles.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} circular UBehaviorTree subtree reference cycles across {} trees.", DetectedCycles.Num(), NodePaths.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} BehaviorTrees ({} subtree edges) are acyclic.", NodePaths.Num(), EdgeTo.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Measures UBehaviorTree nesting depth and total node complexity using an iterative DFS stack against team budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-excessive-tree-depth-and-node-count
 */
/**
 * @begin check-bt-excessive-tree-depth-and-node-count
 * @summary Walks every UBehaviorTree composite hierarchy iteratively to compute max depth, composite count, task count, decorator count, and service count.
 * @topic CodeMode
 */
int32 MaxAllowedDepth = 8;
int32 MaxAllowedNodes = 120;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray OverBudgetTrees;
int32 ScannedTrees = 0;
int32 PeakDepthObserved = 0;
int32 PeakNodesObserved = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("BehaviorTree"))
	{
		continue;
	}

	UBehaviorTree Tree = Cast<UBehaviorTree>(Assets[Index].GetAsset());
	if (Tree == nullptr || Tree.RootNode == nullptr)
	{
		continue;
	}

	ScannedTrees += 1;
	TArray<UBTCompositeNode> StackNodes;
	TArray<int32> StackDepths;
	StackNodes.Add(Tree.RootNode);
	StackDepths.Add(1);

	int32 TreeMaxDepth = 1;
	int32 CompositeCount = 0;
	int32 TaskCount = 0;
	int32 DecoratorCount = 0;
	int32 ServiceCount = 0;

	while (StackNodes.Num() > 0)
	{
		int32 Last = StackNodes.Num() - 1;
		UBTCompositeNode Current = StackNodes[Last];
		int32 CurrentDepth = StackDepths[Last];
		StackNodes.RemoveAt(Last);
		StackDepths.RemoveAt(Last);

		if (Current == nullptr)
		{
			continue;
		}

		CompositeCount += 1;
		ServiceCount += Current.Services.Num();
		if (CurrentDepth > TreeMaxDepth)
		{
			TreeMaxDepth = CurrentDepth;
		}

		int32 ChildCount = Current.GetChildrenNum();
		for (int32 CIdx = 0; CIdx < ChildCount; ++CIdx)
		{
			FBTCompositeChild Child = Current.Children[CIdx];
			DecoratorCount += Child.Decorators.Num();
			if (Child.ChildComposite != nullptr)
			{
				StackNodes.Add(Child.ChildComposite);
				StackDepths.Add(CurrentDepth + 1);
			}
			else if (Child.ChildTask != nullptr)
			{
				TaskCount += 1;
				ServiceCount += Child.ChildTask.Services.Num();
				if (CurrentDepth + 1 > TreeMaxDepth)
				{
					TreeMaxDepth = CurrentDepth + 1;
				}
			}
		}
	}

	int32 TotalNodes = CompositeCount + TaskCount + DecoratorCount + ServiceCount;
	if (TreeMaxDepth > PeakDepthObserved)
	{
		PeakDepthObserved = TreeMaxDepth;
	}
	if (TotalNodes > PeakNodesObserved)
	{
		PeakNodesObserved = TotalNodes;
	}

	if (TreeMaxDepth > MaxAllowedDepth || TotalNodes > MaxAllowedNodes)
	{
		FJsonObject Entry;
		Entry.SetStringField("behaviorTree", Tree.GetPathName());
		Entry.SetNumberField("maxDepth", TreeMaxDepth);
		Entry.SetNumberField("totalNodes", TotalNodes);
		Entry.SetNumberField("composites", CompositeCount);
		Entry.SetNumberField("tasks", TaskCount);
		Entry.SetNumberField("decorators", DecoratorCount);
		Entry.SetNumberField("services", ServiceCount);
		OverBudgetTrees.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBehaviorTrees", ScannedTrees);
Report.SetNumberField("maxAllowedDepth", MaxAllowedDepth);
Report.SetNumberField("maxAllowedNodes", MaxAllowedNodes);
Report.SetNumberField("peakDepthObserved", PeakDepthObserved);
Report.SetNumberField("peakNodesObserved", PeakNodesObserved);
Report.SetNumberField("overBudgetCount", OverBudgetTrees.Num());
Report.SetArrayField("overBudgetTrees", OverBudgetTrees);

if (OverBudgetTrees.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} BehaviorTrees exceeding depth ({}) or node ({}) budgets.", OverBudgetTrees.Num(), MaxAllowedDepth, MaxAllowedNodes);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} BehaviorTrees are within depth and node complexity budgets (peak depth {}, peak nodes {}).", ScannedTrees, PeakDepthObserved, PeakNodesObserved);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

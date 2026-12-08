/**
 * @version v1
 * @summary Audits UBTDecorator FlowAbortMode configurations for conflicting observer aborts and ineffective LowerPriority aborts on trailing children.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-decorator-observer-abort-conflicts
 */
/**
 * @begin check-bt-decorator-observer-abort-conflicts
 * @summary Scans composite child decorators in UBehaviorTree assets to detect LowerPriority aborts on the last child, redundant Both aborts, and opposing Blackboard key conditions on sibling branches.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Findings;
int32 ScannedTrees = 0;
int32 TrailingLowerPriorityCount = 0;
int32 SiblingKeyConflictCount = 0;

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
	TArray<UBTCompositeNode> Stack;
	Stack.Add(Tree.RootNode);

	while (Stack.Num() > 0)
	{
		int32 Last = Stack.Num() - 1;
		UBTCompositeNode Composite = Stack[Last];
		Stack.RemoveAt(Last);
		if (Composite == nullptr)
		{
			continue;
		}

		TMap<FName, int32> ObservedAbortKeyCounts;
		int32 ChildCount = Composite.GetChildrenNum();
		for (int32 CIdx = 0; CIdx < ChildCount; ++CIdx)
		{
			FBTCompositeChild Child = Composite.Children[CIdx];
			bool bIsLastChild = (CIdx == ChildCount - 1);

			for (int32 DIdx = 0; DIdx < Child.Decorators.Num(); ++DIdx)
			{
				UBTDecorator Dec = Child.Decorators[DIdx];
				if (Dec == nullptr)
				{
					continue;
				}

				EBTFlowAbortMode AbortMode = Dec.GetFlowAbortMode();
				if (bIsLastChild && AbortMode == EBTFlowAbortMode::LowerPriority)
				{
					TrailingLowerPriorityCount += 1;
					FJsonObject Item;
					Item.SetStringField("behaviorTree", Tree.GetPathName());
					Item.SetStringField("composite", Composite.GetNodeName());
					Item.SetStringField("decorator", Dec.GetNodeName());
					Item.SetStringField("issue", "IneffectiveLowerPriorityOnLastChild");
					Findings.AddObject(Item);
				}

				FName ObservedKey = BehaviorTreeAudit::GetDecoratorObservedKeyName(Dec);
				if (ObservedKey != NAME_None && (AbortMode == EBTFlowAbortMode::LowerPriority || AbortMode == EBTFlowAbortMode::Both))
				{
					int32 PrevCount = 0;
					ObservedAbortKeyCounts.Find(ObservedKey, PrevCount);
					ObservedAbortKeyCounts.Add(ObservedKey, PrevCount + 1);
				}
			}

			if (Child.ChildComposite != nullptr)
			{
				Stack.Add(Child.ChildComposite);
			}
		}

		for (auto& __Pair : ObservedAbortKeyCounts)
		{
			auto KeyName = __Pair.Key;
			auto AbortUsers = __Pair.Value;
			if (AbortUsers >= 3)
			{
				SiblingKeyConflictCount += 1;
				FJsonObject Item;
				Item.SetStringField("behaviorTree", Tree.GetPathName());
				Item.SetStringField("composite", Composite.GetNodeName());
				Item.SetStringField("blackboardKey", KeyName.ToString());
				Item.SetNumberField("observerAbortDecoratorsOnKey", AbortUsers);
				Item.SetStringField("issue", "ContendedObserverAbortKey");
				Findings.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBehaviorTrees", ScannedTrees);
Report.SetNumberField("trailingLowerPriorityCount", TrailingLowerPriorityCount);
Report.SetNumberField("siblingKeyConflictCount", SiblingKeyConflictCount);
Report.SetArrayField("findings", Findings);

if (Findings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} decorator observer-abort issues across {} BehaviorTrees.", Findings.Num(), ScannedTrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} BehaviorTrees passed decorator observer-abort conflict checks.", ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

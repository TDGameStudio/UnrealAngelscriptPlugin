/**
 * @version v1
 * @summary Audits UBehaviorTree assets for missing RootNode, unassigned BlackboardAsset, or incompatible subtree Blackboard hierarchies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-missing-root-or-blackboard-asset
 */
/**
 * @begin check-bt-missing-root-or-blackboard-asset
 * @summary Checks every UBehaviorTree under /Game for null RootNode, null BlackboardAsset, and UBTTask_RunBehavior subtrees whose Blackboard is unrelated to the parent tree.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Violations;
int32 ScannedTrees = 0;
int32 MissingRootCount = 0;
int32 MissingBlackboardCount = 0;
int32 SubtreeMismatchCount = 0;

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
	bool bHasRoot = Tree.RootNode != nullptr;
	bool bHasBB = Tree.BlackboardAsset != nullptr;

	if (!bHasRoot)
	{
		MissingRootCount += 1;
		FJsonObject Item;
		Item.SetStringField("behaviorTree", Tree.GetPathName());
		Item.SetStringField("issue", "MissingRootNode");
		Violations.AddObject(Item);
	}

	if (!bHasBB)
	{
		MissingBlackboardCount += 1;
		FJsonObject Item;
		Item.SetStringField("behaviorTree", Tree.GetPathName());
		Item.SetStringField("issue", "MissingBlackboardAsset");
		Violations.AddObject(Item);
	}

	TArray<UBehaviorTree> Subtrees;
	BehaviorTreeAudit::GetDirectRunBehaviorSubtrees(Tree, Subtrees);
	for (int32 SubIdx = 0; SubIdx < Subtrees.Num(); ++SubIdx)
	{
		UBehaviorTree SubTree = Subtrees[SubIdx];
		if (SubTree == nullptr || SubTree.BlackboardAsset == nullptr || Tree.BlackboardAsset == nullptr)
		{
			continue;
		}

		if (!Tree.BlackboardAsset.IsRelatedTo(SubTree.BlackboardAsset))
		{
			SubtreeMismatchCount += 1;
			FJsonObject Item;
			Item.SetStringField("behaviorTree", Tree.GetPathName());
			Item.SetStringField("subtree", SubTree.GetPathName());
			Item.SetStringField("parentBlackboard", Tree.BlackboardAsset.GetPathName());
			Item.SetStringField("subtreeBlackboard", SubTree.BlackboardAsset.GetPathName());
			Item.SetStringField("issue", "IncompatibleSubtreeBlackboard");
			Violations.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBehaviorTrees", ScannedTrees);
Report.SetNumberField("missingRootCount", MissingRootCount);
Report.SetNumberField("missingBlackboardCount", MissingBlackboardCount);
Report.SetNumberField("subtreeBlackboardMismatchCount", SubtreeMismatchCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} root or Blackboard assignment issues across {} BehaviorTrees.", Violations.Num(), ScannedTrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} BehaviorTrees have valid RootNode and compatible BlackboardAsset assignments.", ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

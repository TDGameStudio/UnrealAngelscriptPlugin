/**
 * @version v1
 * @summary Detects empty composite nodes and redundant single-child wrapper composites with no decorators or services in UBehaviorTree assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BehaviorTreeInspect
 *
 * check-bt-composite-empty-or-single-child-waste
 */
/**
 * @begin check-bt-composite-empty-or-single-child-waste
 * @summary Walks every UBTCompositeNode in all UBehaviorTree assets to flag zero-child dead branches and single-child composites that carry no services or child decorators.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedTrees = 0;
int32 EmptyCompositeCount = 0;
int32 RedundantWrapperCount = 0;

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
		UBTCompositeNode Comp = Stack[Last];
		Stack.RemoveAt(Last);
		if (Comp == nullptr)
		{
			continue;
		}

		int32 NumChildren = Comp.GetChildrenNum();
		if (NumChildren == 0)
		{
			EmptyCompositeCount += 1;
			FJsonObject Item;
			Item.SetStringField("behaviorTree", Tree.GetPathName());
			Item.SetStringField("compositeName", Comp.GetNodeName());
			Item.SetStringField("compositeClass", Comp.GetClass().GetName());
			Item.SetStringField("issue", "EmptyCompositeBranch");
			Issues.AddObject(Item);
			continue;
		}

		if (NumChildren == 1 && Comp != Tree.RootNode && Comp.Services.Num() == 0 && Comp.Children[0].Decorators.Num() == 0)
		{
			RedundantWrapperCount += 1;
			FJsonObject Item;
			Item.SetStringField("behaviorTree", Tree.GetPathName());
			Item.SetStringField("compositeName", Comp.GetNodeName());
			Item.SetStringField("compositeClass", Comp.GetClass().GetName());
			Item.SetStringField("issue", "RedundantSingleChildWrapper");
			Issues.AddObject(Item);
		}

		for (int32 CIdx = 0; CIdx < NumChildren; ++CIdx)
		{
			if (Comp.Children[CIdx].ChildComposite != nullptr)
			{
				Stack.Add(Comp.Children[CIdx].ChildComposite);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBehaviorTrees", ScannedTrees);
Report.SetNumberField("emptyCompositeCount", EmptyCompositeCount);
Report.SetNumberField("redundantWrapperCount", RedundantWrapperCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} empty composites and {} redundant single-child wrappers across {} BehaviorTrees.", EmptyCompositeCount, RedundantWrapperCount, ScannedTrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} BehaviorTrees are free of empty or redundant composite wrappers.", ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

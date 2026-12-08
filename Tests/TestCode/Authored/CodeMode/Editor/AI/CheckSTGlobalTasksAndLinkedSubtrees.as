/**
 * @version v1
 * @summary Audits UStateTree linked-asset states for null LinkedAsset references, schema mismatches, and recursive linked-tree cycles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StateTreeInspect
 *
 * check-st-global-tasks-and-linked-subtrees
 */
/**
 * @begin check-st-global-tasks-and-linked-subtrees
 * @summary Inspects LinkedAsset states across all UStateTree assets under /Game to flag missing targets, incompatible schemas, and circular linked-asset graphs.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TArray<FString> TreePaths;
TMap<FString, int32> PathToId;
TArray<int32> EdgeHead;
TArray<int32> EdgeTo;
TArray<int32> EdgeNext;

FJsonArray Issues;
int32 NullLinkCount = 0;
int32 SchemaMismatchCount = 0;
int32 CycleCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("StateTree"))
	{
		continue;
	}

	UStateTree Tree = Cast<UStateTree>(Assets[Index].GetAsset());
	if (Tree == nullptr)
	{
		continue;
	}

	FString SrcPath = Tree.GetPathName();
	int32 SrcId = -1;
	if (!PathToId.Find(SrcPath, SrcId))
	{
		SrcId = TreePaths.Num();
		TreePaths.Add(SrcPath);
		PathToId.Add(SrcPath, SrcId);
		EdgeHead.Add(-1);
	}

	TArray<FString> StateNames;
	TArray<UStateTree> LinkedTrees;
	TArray<bool> SchemaMatches;
	StateTreeAudit::CollectLinkedAssetStates(Tree, StateNames, LinkedTrees, SchemaMatches);

	for (int32 LIdx = 0; LIdx < StateNames.Num(); ++LIdx)
	{
		UStateTree Target = LinkedTrees[LIdx];
		if (Target == nullptr)
		{
			NullLinkCount += 1;
			FJsonObject Item;
			Item.SetStringField("stateTreePath", SrcPath);
			Item.SetStringField("stateName", StateNames[LIdx]);
			Item.SetStringField("issue", "NullLinkedStateTreeAsset");
			Issues.AddObject(Item);
			continue;
		}

		if (!SchemaMatches[LIdx])
		{
			SchemaMismatchCount += 1;
			FJsonObject Item;
			Item.SetStringField("stateTreePath", SrcPath);
			Item.SetStringField("stateName", StateNames[LIdx]);
			Item.SetStringField("linkedAsset", Target.GetPathName());
			Item.SetStringField("issue", "LinkedStateTreeSchemaMismatch");
			Issues.AddObject(Item);
		}

		FString DstPath = Target.GetPathName();
		int32 DstId = -1;
		if (!PathToId.Find(DstPath, DstId))
		{
			DstId = TreePaths.Num();
			TreePaths.Add(DstPath);
			PathToId.Add(DstPath, DstId);
			EdgeHead.Add(-1);
		}

		int32 EIdx = EdgeTo.Num();
		EdgeTo.Add(DstId);
		EdgeNext.Add(EdgeHead[SrcId]);
		EdgeHead[SrcId] = EIdx;
	}
}

TArray<int32> Color;
Color.SetNum(TreePaths.Num());
for (int32 I = 0; I < Color.Num(); ++I)
{
	Color[I] = 0;
}

for (int32 Start = 0; Start < TreePaths.Num(); ++Start)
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
			CycleCount += 1;
			FJsonObject Item;
			Item.SetStringField("fromStateTree", TreePaths[U]);
			Item.SetStringField("toStateTree", TreePaths[V]);
			Item.SetStringField("issue", "CircularLinkedStateTreeCycle");
			Issues.AddObject(Item);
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
Report.SetNumberField("scannedStateTrees", TreePaths.Num());
Report.SetNumberField("nullLinkCount", NullLinkCount);
Report.SetNumberField("schemaMismatchCount", SchemaMismatchCount);
Report.SetNumberField("cycleCount", CycleCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} StateTree linked-subtree issues ({} null, {} schema mismatches, {} cycles).", Issues.Num(), NullLinkCount, SchemaMismatchCount, CycleCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UStateTree assets have valid, schema-compatible, acyclic linked subtrees.", TreePaths.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

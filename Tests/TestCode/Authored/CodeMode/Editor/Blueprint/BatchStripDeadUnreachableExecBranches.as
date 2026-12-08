/**
 * @version v1
 * @summary Performs forward execution reachability traversal in Blueprint EventGraphs to prune unreachable dead node islands.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-strip-dead-unreachable-exec-branches
 */
/**
 * @begin batch-strip-dead-unreachable-exec-branches
 * @summary Traverses reachable execution chains from event entry nodes in UbergraphPages and removes disconnected dead exec nodes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), Assets, true);

bool bDryRun = true;
int32 DeadNodesFound = 0;
int32 AffectedBlueprints = 0;
FJsonArray DeadIslandSummary;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	int32 DeadInBP = 0;
	for (int32 GIdx = 0; GIdx < BP.UbergraphPages.Num(); ++GIdx)
	{
		UEdGraph Graph = BP.UbergraphPages[GIdx];
		if (Graph == nullptr)
		{
			continue;
		}

		TSet<UEdGraphNode> Reachable;
		TArray<UEdGraphNode> Queue;

		for (int32 NIdx = 0; NIdx < Graph.Nodes.Num(); ++NIdx)
		{
			UEdGraphNode Node = Graph.Nodes[NIdx];
			if (Cast<UK2Node_Event>(Node) != nullptr || Cast<UK2Node_CustomEvent>(Node) != nullptr || Cast<UK2Node_InputAction>(Node) != nullptr)
			{
				Reachable.Add(Node);
				Queue.Add(Node);
			}
		}

		int32 Cursor = 0;
		while (Cursor < Queue.Num())
		{
			UEdGraphNode Current = Queue[Cursor];
			Cursor += 1;

			for (int32 PIdx = 0; PIdx < Current.Pins.Num(); ++PIdx)
			{
				UEdGraphPin Pin = Current.Pins[PIdx];
				if (Pin.Direction != EGPD_Output || Pin.PinType.PinCategory != FName("exec"))
				{
					continue;
				}
				for (int32 LIdx = 0; LIdx < Pin.LinkedTo.Num(); ++LIdx)
				{
					UEdGraphNode NextNode = Pin.LinkedTo[LIdx].GetOwningNode();
					if (NextNode != nullptr && !Reachable.Contains(NextNode))
					{
						Reachable.Add(NextNode);
						Queue.Add(NextNode);
					}
				}
			}
		}

		TArray<UEdGraphNode> UnreachableExecNodes;
		for (int32 NIdx = 0; NIdx < Graph.Nodes.Num(); ++NIdx)
		{
			UEdGraphNode Node = Graph.Nodes[NIdx];
			if (Reachable.Contains(Node) || Cast<UEdGraphNode_Comment>(Node) != nullptr)
			{
				continue;
			}

			bool bHasExecPin = false;
			for (int32 PIdx = 0; PIdx < Node.Pins.Num(); ++PIdx)
			{
				if (Node.Pins[PIdx].PinType.PinCategory == FName("exec"))
				{
					bHasExecPin = true;
					break;
				}
			}

			if (bHasExecPin)
			{
				UnreachableExecNodes.Add(Node);
			}
		}

		if (UnreachableExecNodes.Num() > 0)
		{
			DeadInBP += UnreachableExecNodes.Num();
			DeadNodesFound += UnreachableExecNodes.Num();
			if (!bDryRun)
			{
				BP.Modify();
				Graph.Modify();
				for (int32 UIdx = 0; UIdx < UnreachableExecNodes.Num(); ++UIdx)
				{
					UnreachableExecNodes[UIdx].BreakAllNodeLinks();
					FBlueprintEditorUtils::RemoveNode(BP, UnreachableExecNodes[UIdx], true);
				}
			}
		}
	}

	if (DeadInBP > 0)
	{
		AffectedBlueprints += 1;
		if (!bDryRun)
		{
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
			FKismetEditorUtilities::CompileBlueprint(BP);
		}

		FJsonObject Entry;
		Entry.SetStringField("blueprint", Asset.PackageName.ToString());
		Entry.SetNumberField("unreachableExecNodes", DeadInBP);
		DeadIslandSummary.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetBoolField("dryRun", bDryRun);
Report.SetNumberField("deadExecNodesFound", DeadNodesFound);
Report.SetNumberField("affectedBlueprints", AffectedBlueprints);
Report.SetArrayField("deadIslandSummary", DeadIslandSummary);

UE_LOGFMT(LogAngelscript, Log, "Found {} unreachable dead exec nodes across {} Blueprints (dryRun={}).", DeadNodesFound, AffectedBlueprints, bDryRun);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

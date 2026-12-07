/**
 * @version v1
 * @summary Safely removes obsolete debug draw nodes from shipping Blueprints by stitching upstream and downstream execution pins together.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-strip-obsolete-debug-nodes-shipping-b-ps
 */
/**
 * @begin batch-strip-obsolete-debug-nodes-shipping-b-ps
 * @summary Bypasses DrawDebugSphere, DrawDebugLine, and DrawDebugString nodes by reconnecting exec wires directly before deleting the debug node.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/Gameplay", Assets, true);

TSet<FName> DebugFunctionsToStrip;
DebugFunctionsToStrip.Add(n"DrawDebugSphere");
DebugFunctionsToStrip.Add(n"DrawDebugLine");
DebugFunctionsToStrip.Add(n"DrawDebugString");
DebugFunctionsToStrip.Add(n"DrawDebugBox");

int32 StrippedNodeCount = 0;
int32 ModifiedBlueprints = 0;
FJsonArray StrippedSummary;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != n"Blueprint")
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	TArray<UEdGraph> Graphs;
	BP.GetAllGraphs(Graphs);
	int32 StrippedInBP = 0;

	for (int32 GIdx = 0; GIdx < Graphs.Num(); ++GIdx)
	{
		UEdGraph Graph = Graphs[GIdx];
		TArray<UEdGraphNode> Nodes = Graph.Nodes;
		for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
		{
			UK2Node_CallFunction CallNode = Cast<UK2Node_CallFunction>(Nodes[NIdx]);
			if (CallNode == nullptr)
			{
				continue;
			}

			FName FuncName = CallNode.FunctionReference.GetMemberName();
			if (!DebugFunctionsToStrip.Contains(FuncName))
			{
				continue;
			}

			BP.Modify();
			Graph.Modify();

			UEdGraphPin ExecIn = CallNode.FindPin(n"execute");
			UEdGraphPin ExecOut = CallNode.FindPin(n"then");
			if (ExecIn != nullptr && ExecOut != nullptr && ExecOut.LinkedTo.Num() > 0)
			{
				TArray<UEdGraphPin> UpstreamPins = ExecIn.LinkedTo;
				TArray<UEdGraphPin> DownstreamPins = ExecOut.LinkedTo;
				for (int32 UIdx = 0; UIdx < UpstreamPins.Num(); ++UIdx)
				{
					for (int32 DIdx = 0; DIdx < DownstreamPins.Num(); ++DIdx)
					{
						UpstreamPins[UIdx].MakeLinkTo(DownstreamPins[DIdx]);
					}
				}
			}

			CallNode.BreakAllNodeLinks();
			FBlueprintEditorUtils::RemoveNode(BP, CallNode, true);
			StrippedInBP += 1;
			StrippedNodeCount += 1;
		}
	}

	if (StrippedInBP > 0)
	{
		ModifiedBlueprints += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
		FKismetEditorUtilities::CompileBlueprint(BP);

		FJsonObject Entry;
		Entry.SetStringField("blueprint", Asset.PackageName.ToString());
		Entry.SetNumberField("strippedDebugNodes", StrippedInBP);
		StrippedSummary.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("strippedNodeCount", StrippedNodeCount);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("strippedSummary", StrippedSummary);

Log(f"Stripped {StrippedNodeCount} debug draw nodes across {ModifiedBlueprints} shipping Blueprints with exec chains stitched cleanly.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

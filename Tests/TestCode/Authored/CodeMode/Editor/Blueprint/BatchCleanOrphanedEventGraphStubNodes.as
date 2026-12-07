/**
 * @version v1
 * @summary Batch cleans disconnected ghost event stub nodes like empty ReceiveTick and ReceiveBeginPlay from Blueprint EventGraphs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-clean-orphaned-event-graph-stub-nodes
 */
/**
 * @begin batch-clean-orphaned-event-graph-stub-nodes
 * @summary Removes unwired UK2Node_Event stubs from UbergraphPages to stop Blueprints from registering unnecessary tick and overlap callbacks.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

TSet<FName> GhostEventTargets;
GhostEventTargets.Add(n"ReceiveTick");
GhostEventTargets.Add(n"ReceiveBeginPlay");
GhostEventTargets.Add(n"ReceiveActorBeginOverlap");
GhostEventTargets.Add(n"Tick");
GhostEventTargets.Add(n"Construct");

int32 RemovedStubs = 0;
int32 TickStubsRemoved = 0;
int32 ModifiedBlueprints = 0;
FJsonArray CleanedBPs;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != n"Blueprint" && Asset.AssetClassPath.AssetName != n"WidgetBlueprint")
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	int32 RemovedInBP = 0;
	for (int32 GIdx = 0; GIdx < BP.UbergraphPages.Num(); ++GIdx)
	{
		UEdGraph Graph = BP.UbergraphPages[GIdx];
		if (Graph == nullptr)
		{
			continue;
		}

		TArray<UEdGraphNode> Nodes = Graph.Nodes;
		for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
		{
			UK2Node_Event EventNode = Cast<UK2Node_Event>(Nodes[NIdx]);
			if (EventNode == nullptr)
			{
				continue;
			}

			FName EventName = EventNode.EventReference.GetMemberName();
			if (!GhostEventTargets.Contains(EventName))
			{
				continue;
			}

			UEdGraphPin ThenPin = EventNode.FindPin(n"then");
			if (ThenPin != nullptr && ThenPin.LinkedTo.Num() > 0)
			{
				continue;
			}

			BP.Modify();
			Graph.Modify();
			FBlueprintEditorUtils::RemoveNode(BP, EventNode, true);
			RemovedInBP += 1;
			RemovedStubs += 1;
			if (EventName == n"ReceiveTick" || EventName == n"Tick")
			{
				TickStubsRemoved += 1;
			}
		}
	}

	if (RemovedInBP > 0)
	{
		ModifiedBlueprints += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
		FKismetEditorUtilities::CompileBlueprint(BP);

		FJsonObject Item;
		Item.SetStringField("blueprint", Asset.PackageName.ToString());
		Item.SetNumberField("removedGhostEvents", RemovedInBP);
		CleanedBPs.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("removedGhostStubs", RemovedStubs);
Report.SetNumberField("removedTickStubs", TickStubsRemoved);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("cleanedBlueprints", CleanedBPs);

Log(f"Removed {RemovedStubs} disconnected ghost event stubs ({TickStubsRemoved} Tick stubs) across {ModifiedBlueprints} Blueprints.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

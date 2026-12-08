/**
 * @version v1
 * @summary Audits Blueprint EventGraph ReceiveTick nodes to separate active tick chains from disconnected ghost tick events.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-active-event-tick-exec-chains
 */
/**
 * @begin check-active-event-tick-exec-chains
 * @summary Inspects UK2Node_Event ReceiveTick nodes across Blueprints and reports active tick chain depth versus disconnected ghost ticks.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

FJsonArray ActiveTickBlueprints;
FJsonArray GhostTickBlueprints;
int32 ScannedBlueprints = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	ScannedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintNodeInfo> Nodes = BlueprintAudit::GetAllNodes(PackagePath);

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		if (Node.NodeClass != "K2Node_Event" || Node.EventFunctionName != "ReceiveTick")
		{
			continue;
		}

		if (Node.bHasActiveExecOutput)
		{
			int32 DownstreamCount = BlueprintAudit::CountReachableExecNodes(PackagePath, Node.NodeGuid);
			FJsonObject ActiveEntry;
			ActiveEntry.SetStringField("package", PackagePath);
			ActiveEntry.SetStringField("graph", Node.GraphName);
			ActiveEntry.SetNumberField("reachableExecNodes", DownstreamCount);
			ActiveEntry.SetBoolField("heavyTickChain", DownstreamCount >= 15);
			ActiveTickBlueprints.AddObject(ActiveEntry);
		}
		else
		{
			FJsonObject GhostEntry;
			GhostEntry.SetStringField("package", PackagePath);
			GhostEntry.SetStringField("graph", Node.GraphName);
			GhostTickBlueprints.AddObject(GhostEntry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprints", ScannedBlueprints);
Report.SetNumberField("activeTickCount", ActiveTickBlueprints.Num());
Report.SetNumberField("ghostTickCount", GhostTickBlueprints.Num());
Report.SetArrayField("activeTickBlueprints", ActiveTickBlueprints);
Report.SetArrayField("ghostTickBlueprints", GhostTickBlueprints);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints: {} active ReceiveTick chains and {} ghost Tick nodes.", ScannedBlueprints, ActiveTickBlueprints.Num(), GhostTickBlueprints.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

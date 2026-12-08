/**
 * @version v1
 * @summary Measures node count, pin count, and graph count per Blueprint to flag monolithic spaghetti EventGraphs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * profile-blueprint-graph-node-density-and-bloat
 */
/**
 * @begin profile-blueprint-graph-node-density-and-bloat
 * @summary Audits Blueprint graph sizes and flags assets whose total node count exceeds 250 or single EventGraph exceeds 150 nodes.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

const int32 TotalNodeLimit = 250;
const int32 SingleGraphNodeLimit = 150;
FJsonArray BloatedBlueprints;
int32 AuditedBlueprints = 0;
int32 MaxNodeCountObserved = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintGraphSummary> Graphs = BlueprintAudit::GetGraphSummaries(PackagePath);

	int32 TotalNodes = 0;
	int32 TotalPins = 0;
	int32 LargestGraphNodes = 0;
	FString LargestGraphName;

	for (int32 GraphIdx = 0; GraphIdx < Graphs.Num(); ++GraphIdx)
	{
		FBlueprintGraphSummary Graph = Graphs[GraphIdx];
		TotalNodes += Graph.NodeCount;
		TotalPins += Graph.PinCount;
		if (Graph.NodeCount > LargestGraphNodes)
		{
			LargestGraphNodes = Graph.NodeCount;
			LargestGraphName = Graph.GraphName;
		}
	}

	if (TotalNodes > MaxNodeCountObserved)
	{
		MaxNodeCountObserved = TotalNodes;
	}

	if (TotalNodes > TotalNodeLimit || LargestGraphNodes > SingleGraphNodeLimit)
	{
		FJsonObject Entry;
		Entry.SetStringField("package", PackagePath);
		Entry.SetNumberField("graphCount", Graphs.Num());
		Entry.SetNumberField("totalNodes", TotalNodes);
		Entry.SetNumberField("totalPins", TotalPins);
		Entry.SetStringField("largestGraph", LargestGraphName);
		Entry.SetNumberField("largestGraphNodes", LargestGraphNodes);
		BloatedBlueprints.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("bloatedBlueprintCount", BloatedBlueprints.Num());
Report.SetNumberField("maxNodeCountObserved", MaxNodeCountObserved);
Report.SetArrayField("bloatedBlueprints", BloatedBlueprints);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints: {} exceeded node density limits (max observed: {} nodes).", AuditedBlueprints, BloatedBlueprints.Num(), MaxNodeCountObserved);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Flags PCG SelfPruning, Distance, and Difference nodes configured with expensive spatial search radii or quadratic pruning modes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * check-pcg-expensive-density-filter-self-prunin
 */
/**
 * @begin check-pcg-expensive-density-filter-self-prunin
 * @summary Inspects UPCGSelfPruningSettings and UPCGDistanceSettings across PCG graphs for oversized radius queries and unoptimized pruning modes.
 * @topic CodeMode
 */
float32 MaxDistanceQueryRadius = 2500.0f;

TArray<FAssetData> PcgAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/PCG"), PcgAssets, true);

FJsonArray ExpensiveSpatialNodes;
int32 AuditedSpatialNodes = 0;

for (int32 Index = 0; Index < PcgAssets.Num(); ++Index)
{
	UPCGGraph Graph = Cast<UPCGGraph>(PcgAssets[Index].GetAsset());
	if (Graph == nullptr)
	{
		continue;
	}

	TArray<UPCGNode> Nodes = Graph.GetNodes();
	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		UPCGNode Node = Nodes[NodeIdx];
		if (Node == nullptr || Node.GetSettings() == nullptr)
		{
			continue;
		}

		UPCGSelfPruningSettings SelfPrune = Cast<UPCGSelfPruningSettings>(Node.GetSettings());
		if (SelfPrune != nullptr && SelfPrune.bEnabled)
		{
			AuditedSpatialNodes += 1;
			if (SelfPrune.RadiusSimilarityFactor < 0.1f && !SelfPrune.bRandomizedPruning)
			{
				FJsonObject Entry;
				Entry.SetStringField("graphPath", Graph.GetPathName());
				Entry.SetStringField("nodeTitle", Node.GetNodeTitle().ToString());
				Entry.SetStringField("nodeType", "SelfPruning");
				Entry.SetNumberField("radiusSimilarityFactor", SelfPrune.RadiusSimilarityFactor);
				ExpensiveSpatialNodes.AddObject(Entry);
			}
			continue;
		}

		UPCGDistanceSettings DistNode = Cast<UPCGDistanceSettings>(Node.GetSettings());
		if (DistNode != nullptr && DistNode.bEnabled)
		{
			AuditedSpatialNodes += 1;
			if (DistNode.MaximumDistance > MaxDistanceQueryRadius)
			{
				FJsonObject Entry;
				Entry.SetStringField("graphPath", Graph.GetPathName());
				Entry.SetStringField("nodeTitle", Node.GetNodeTitle().ToString());
				Entry.SetStringField("nodeType", "Distance");
				Entry.SetNumberField("maximumDistance", DistNode.MaximumDistance);
				ExpensiveSpatialNodes.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSpatialNodes", AuditedSpatialNodes);
Report.SetNumberField("flaggedCount", ExpensiveSpatialNodes.Num());
Report.SetArrayField("flaggedSpatialNodes", ExpensiveSpatialNodes);

UE_LOGFMT(LogAngelscript, Log, "Audited {} PCG spatial pruning and distance nodes; flagged {} expensive configurations.", AuditedSpatialNodes, ExpensiveSpatialNodes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

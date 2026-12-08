/**
 * @version v1
 * @summary Traverses UPCGGraph assets and counts UPCGNode instances and pin edges to flag overly monolithic PCG graphs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * check-pcg-graph-excessive-node-count-complexit
 */
/**
 * @begin check-pcg-graph-excessive-node-count-complexit
 * @summary Computes node count, edge count, and maximum fan-out across /Game/PCG graphs to highlight graphs that should be split into subgraphs.
 * @topic CodeMode
 */
int32 MaxNodeCountBudget = 120;
int32 MaxNodeFanOutBudget = 12;

TArray<FAssetData> PcgAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/PCG"), PcgAssets, true);

FJsonArray ComplexGraphs;
int32 AuditedGraphs = 0;

for (int32 Index = 0; Index < PcgAssets.Num(); ++Index)
{
	UPCGGraph Graph = Cast<UPCGGraph>(PcgAssets[Index].GetAsset());
	if (Graph == nullptr)
	{
		continue;
	}

	AuditedGraphs += 1;
	TArray<UPCGNode> Nodes = Graph.GetNodes();
	int32 TotalEdges = 0;
	int32 PeakFanOut = 0;

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		UPCGNode Node = Nodes[NodeIdx];
		if (Node == nullptr)
		{
			continue;
		}

		int32 OutEdges = PcgAudit::CountNodeOutputEdges(Node);
		TotalEdges += OutEdges;
		if (OutEdges > PeakFanOut)
		{
			PeakFanOut = OutEdges;
		}
	}

	if (Nodes.Num() > MaxNodeCountBudget || PeakFanOut > MaxNodeFanOutBudget)
	{
		FJsonObject Entry;
		Entry.SetStringField("graphPath", Graph.GetPathName());
		Entry.SetNumberField("nodeCount", Nodes.Num());
		Entry.SetNumberField("edgeCount", TotalEdges);
		Entry.SetNumberField("peakFanOut", PeakFanOut);
		ComplexGraphs.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedGraphs", AuditedGraphs);
Report.SetNumberField("maxNodeCountBudget", MaxNodeCountBudget);
Report.SetNumberField("complexGraphCount", ComplexGraphs.Num());
Report.SetArrayField("complexGraphs", ComplexGraphs);

UE_LOGFMT(LogAngelscript, Log, "Audited {} PCG graphs; {} exceed node count or fan-out complexity budgets.", AuditedGraphs, ComplexGraphs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

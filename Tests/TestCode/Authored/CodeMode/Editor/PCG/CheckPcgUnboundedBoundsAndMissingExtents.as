/**
 * @version v1
 * @summary Detects PCG graph generator and spatial query nodes configured as unbounded without downstream bounds clamping.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * check-pcg-unbounded-bounds-and-missing-extents
 */
/**
 * @begin check-pcg-unbounded-bounds-and-missing-extents
 * @summary Scans UPCGGraph nodes for unbounded grids, landscape queries, or world ray hits lacking a downstream bounds modifier.
 * @topic CodeMode
 */
TArray<FAssetData> PcgAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/PCG"), PcgAssets, true);

FJsonArray UnboundedFindings;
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
	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		UPCGNode Node = Nodes[NodeIdx];
		if (Node == nullptr || Node.GetSettings() == nullptr)
		{
			continue;
		}

		FPCGNodeBoundsAudit BoundsAudit = PcgAudit::InspectNodeBoundsSafety(Node);
		if (BoundsAudit.bIsUnbounded && !BoundsAudit.bHasDownstreamBoundsClamp)
		{
			FJsonObject Entry;
			Entry.SetStringField("graphPath", Graph.GetPathName());
			Entry.SetStringField("nodeTitle", Node.GetNodeTitle().ToString());
			Entry.SetStringField("settingsClass", Node.GetSettings().GetClass().GetName());
			Entry.SetBoolField("unbounded", BoundsAudit.bIsUnbounded);
			Entry.SetBoolField("hasBoundsInputConnected", BoundsAudit.bHasBoundsInputConnected);
			UnboundedFindings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedGraphs", AuditedGraphs);
Report.SetNumberField("unboundedNodeCount", UnboundedFindings.Num());
Report.SetArrayField("unboundedNodes", UnboundedFindings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} PCG graphs; found {} unbounded nodes without downstream bounds clamping.", AuditedGraphs, UnboundedFindings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

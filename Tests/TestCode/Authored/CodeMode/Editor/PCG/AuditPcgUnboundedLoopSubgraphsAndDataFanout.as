/**
 * @version v1
 * @summary Audits PCG Loop subgraphs and Attribute Partition nodes for unbounded iteration counts or high-cardinality fan-out bottlenecks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * audit-pcg-unbounded-loop-subgraphs-and-data-fanout
 */
/**
 * @begin audit-pcg-unbounded-loop-subgraphs-and-data-fanout
 * @summary Scans UPCGLoopNode and UPCGAttributePartitionSettings nodes across PCG graphs to detect unguarded loop fan-out.
 * @topic CodeMode
 */
TArray<FAssetData> PcgAssets;
AssetRegistry::GetAssetsByPath(n"/Game/PCG", PcgAssets, true);

FJsonArray LoopRisks;
int32 AuditedLoopNodes = 0;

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

		FPCGLoopFanoutAudit LoopAudit = PcgAudit::InspectLoopOrPartitionNode(Node);
		if (!LoopAudit.bIsLoopOrPartition)
		{
			continue;
		}

		AuditedLoopNodes += 1;
		if (LoopAudit.bUnboundedLoopInput || LoopAudit.PartitionKeyCount > 3 || LoopAudit.bNestedInsideLoop)
		{
			FJsonObject Entry;
			Entry.SetStringField("graphPath", Graph.GetPathName());
			Entry.SetStringField("nodeTitle", Node.GetNodeTitle().ToString());
			Entry.SetStringField("nodeKind", LoopAudit.NodeKind);
			Entry.SetBoolField("unboundedLoopInput", LoopAudit.bUnboundedLoopInput);
			Entry.SetNumberField("partitionKeyCount", LoopAudit.PartitionKeyCount);
			Entry.SetBoolField("nestedInsideLoop", LoopAudit.bNestedInsideLoop);
			LoopRisks.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedLoopAndPartitionNodes", AuditedLoopNodes);
Report.SetNumberField("flaggedRiskCount", LoopRisks.Num());
Report.SetArrayField("loopRisks", LoopRisks);

Log(f"Audited {AuditedLoopNodes} PCG loop and partition nodes; flagged {LoopRisks.Num()} unbounded or nested fan-out risks.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

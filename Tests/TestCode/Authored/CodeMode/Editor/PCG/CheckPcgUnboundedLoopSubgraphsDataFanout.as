/**
 * @version v1
 * @summary Audits PCG Loop subgraphs and Attribute Partition nodes for unbounded iteration counts or high-cardinality fan-out bottlenecks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * check-pcg-unbounded-loop-subgraphs-data-fanout
 */
/**
 * @begin check-pcg-unbounded-loop-subgraphs-data-fanout
 * @summary Scans UPCGLoopNode and UPCGAttributePartitionSettings nodes across PCG graphs to detect unguarded loop fan-out.
 * @topic CodeMode
 */
TArray<FAssetData> PcgAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/PCG"), PcgAssets, true);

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

UE_LOGFMT(LogAngelscript, Log, "Audited {} PCG loop and partition nodes; flagged {} unbounded or nested fan-out risks.", AuditedLoopNodes, LoopRisks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

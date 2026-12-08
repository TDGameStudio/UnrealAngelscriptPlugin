/**
 * @version v1
 * @summary Inspects UDataflow graph assets to detect missing terminal output nodes, broken pin connections, and unreferenced evaluation subgraphs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataflowCloth
 *
 * check-dataflow-graph-invalid-connections-term
 */
/**
 * @begin check-dataflow-graph-invalid-connections-term
 * @summary Audits UDataflow assets across /Game for broken links, orphaned nodes, and absent terminal nodes.
 * @topic CodeMode
 */
TArray<FAssetData> DataflowAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/DataflowEngine"), FName("Dataflow")), DataflowAssets);

FJsonArray BrokenGraphs;
int32 AuditedGraphs = 0;

for (int32 Index = 0; Index < DataflowAssets.Num(); ++Index)
{
	UDataflow Dataflow = Cast<UDataflow>(DataflowAssets[Index].GetAsset());
	if (Dataflow == nullptr)
	{
		continue;
	}

	AuditedGraphs += 1;
	FDataflowGraphHealth Health = DataflowAudit::ValidateGraphTopology(Dataflow);

	if (!Health.bHasTerminalNode || Health.BrokenPinLinkCount > 0 || Health.OrphanedNodeCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("dataflowPath", Dataflow.GetPathName());
		Entry.SetNumberField("totalNodes", Health.TotalNodeCount);
		Entry.SetBoolField("hasTerminalNode", Health.bHasTerminalNode);
		Entry.SetNumberField("brokenPinLinks", Health.BrokenPinLinkCount);
		Entry.SetNumberField("orphanedNodes", Health.OrphanedNodeCount);
		BrokenGraphs.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedDataflowGraphs", AuditedGraphs);
Report.SetNumberField("invalidGraphCount", BrokenGraphs.Num());
Report.SetArrayField("invalidGraphs", BrokenGraphs);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Dataflow graphs; found {} with missing terminals, broken links, or orphaned nodes.", AuditedGraphs, BrokenGraphs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

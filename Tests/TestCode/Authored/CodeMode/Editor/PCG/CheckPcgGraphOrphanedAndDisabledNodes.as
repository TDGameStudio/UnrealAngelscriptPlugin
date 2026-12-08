/**
 * @version v1
 * @summary Walks PCG graph reachability from Output nodes to identify orphaned dead branches, disabled nodes, and left-on debug overlays.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * check-pcg-graph-orphaned-and-disabled-nodes
 */
/**
 * @begin check-pcg-graph-orphaned-and-disabled-nodes
 * @summary Reports unreachable nodes, disabled nodes, and active bDebug visualization flags across all /Game/PCG graphs.
 * @topic CodeMode
 */
TArray<FAssetData> PcgAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/PCG"), PcgAssets, true);

FJsonArray GraphHygieneReports;
int32 TotalOrphaned = 0;
int32 TotalDebugLeftOn = 0;

for (int32 Index = 0; Index < PcgAssets.Num(); ++Index)
{
	UPCGGraph Graph = Cast<UPCGGraph>(PcgAssets[Index].GetAsset());
	if (Graph == nullptr)
	{
		continue;
	}

	FPCGGraphHygieneStats Hygiene = PcgAudit::AnalyzeGraphReachabilityAndDebug(Graph);
	TotalOrphaned += Hygiene.OrphanedNodeCount;
	TotalDebugLeftOn += Hygiene.DebugEnabledNodeCount;

	if (Hygiene.OrphanedNodeCount > 0 || Hygiene.DisabledNodeCount > 0 || Hygiene.DebugEnabledNodeCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("graphPath", Graph.GetPathName());
		Entry.SetNumberField("totalNodes", Hygiene.TotalNodeCount);
		Entry.SetNumberField("orphanedNodes", Hygiene.OrphanedNodeCount);
		Entry.SetNumberField("disabledNodes", Hygiene.DisabledNodeCount);
		Entry.SetNumberField("debugEnabledNodes", Hygiene.DebugEnabledNodeCount);
		GraphHygieneReports.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalOrphanedNodes", TotalOrphaned);
Report.SetNumberField("totalDebugEnabledNodes", TotalDebugLeftOn);
Report.SetNumberField("graphsWithHygieneIssues", GraphHygieneReports.Num());
Report.SetArrayField("graphs", GraphHygieneReports);

UE_LOGFMT(LogAngelscript, Log, "Found {} orphaned nodes and {} debug-enabled nodes across {} PCG graphs.", TotalOrphaned, TotalDebugLeftOn, GraphHygieneReports.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

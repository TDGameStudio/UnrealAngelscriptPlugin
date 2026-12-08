/**
 * @version v1
 * @summary Inspects PCG hierarchical generation settings and HiGen grid size nodes to catch mismatched cell sizes on open-world graphs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * check-pcg-runtime-hierarchical-generation-gri
 */
/**
 * @begin check-pcg-runtime-hierarchical-generation-gri
 * @summary Audits UPCGGraph HiGen enablement and UPCGHiGenGridSizeSettings transitions for invalid coarse-to-fine grid ratios.
 * @topic CodeMode
 */
TArray<FAssetData> PcgAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/PCG/OpenWorld"), PcgAssets, true);

FJsonArray HiGenIssues;
int32 AuditedGraphs = 0;

for (int32 Index = 0; Index < PcgAssets.Num(); ++Index)
{
	UPCGGraph Graph = Cast<UPCGGraph>(PcgAssets[Index].GetAsset());
	if (Graph == nullptr)
	{
		continue;
	}

	AuditedGraphs += 1;
	FPCGHiGenAuditResult HiGen = PcgAudit::InspectHierarchicalGeneration(Graph);

	if (!HiGen.bUseHierarchicalGeneration || HiGen.bHasFineToCoarseDependency || HiGen.DefaultGridSizeCm > 25600)
	{
		FJsonObject Entry;
		Entry.SetStringField("graphPath", Graph.GetPathName());
		Entry.SetBoolField("useHierarchicalGeneration", HiGen.bUseHierarchicalGeneration);
		Entry.SetNumberField("defaultGridSizeCm", HiGen.DefaultGridSizeCm);
		Entry.SetNumberField("hiGenGridNodeCount", HiGen.GridSizeNodeCount);
		Entry.SetBoolField("hasFineToCoarseDependency", HiGen.bHasFineToCoarseDependency);
		HiGenIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedOpenWorldGraphs", AuditedGraphs);
Report.SetNumberField("hiGenIssueCount", HiGenIssues.Num());
Report.SetArrayField("hiGenIssues", HiGenIssues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} open-world PCG graphs; {} have HiGen grid size or dependency issues.", AuditedGraphs, HiGenIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

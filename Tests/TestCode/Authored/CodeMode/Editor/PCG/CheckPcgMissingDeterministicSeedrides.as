/**
 * @version v1
 * @summary Audits UPCGSettings nodes across PCG graphs for disabled seeds or colliding duplicate seeds that create repetitive procedural layouts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * check-pcg-missing-deterministic-seedrides
 */
/**
 * @begin check-pcg-missing-deterministic-seedrides
 * @summary Checks seed-capable PCG nodes for disabled bUseSeed flags and identical seed collisions within the same graph.
 * @topic CodeMode
 */
TArray<FAssetData> PcgAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/PCG", PcgAssets, true);

FJsonArray SeedIssues;
int32 AuditedSeedNodes = 0;

for (int32 Index = 0; Index < PcgAssets.Num(); ++Index)
{
	UPCGGraph Graph = Cast<UPCGGraph>(PcgAssets[Index].GetAsset());
	if (Graph == nullptr)
	{
		continue;
	}

	TMap<int32, int32> SeedHistogram;
	TArray<UPCGNode> Nodes = Graph.GetNodes();

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		UPCGNode Node = Nodes[NodeIdx];
		if (Node == nullptr || Node.GetSettings() == nullptr)
		{
			continue;
		}

		UPCGSettings Settings = Node.GetSettings();
		if (!Settings.HasFlippedTitleLines() && !PcgAudit::SupportsRandomSeed(Settings))
		{
			continue;
		}

		AuditedSeedNodes += 1;
		if (!Settings.UseSeed())
		{
			FJsonObject Entry;
			Entry.SetStringField("graphPath", Graph.GetPathName());
			Entry.SetStringField("nodeTitle", Node.GetNodeTitle().ToString());
			Entry.SetStringField("issue", "SeedDisabled");
			Entry.SetNumberField("seedValue", Settings.Seed);
			SeedIssues.AddObject(Entry);
			continue;
		}

		int32 ExistingCount = 0;
		SeedHistogram.Find(Settings.Seed, ExistingCount);
		SeedHistogram.Add(Settings.Seed, ExistingCount + 1);
	}

	for (auto SeedValue, auto Collisions : SeedHistogram)
	{
		if (Collisions > 3)
		{
			FJsonObject Entry;
			Entry.SetStringField("graphPath", Graph.GetPathName());
			Entry.SetStringField("issue", "DuplicateSeedCluster");
			Entry.SetNumberField("seedValue", SeedValue);
			Entry.SetNumberField("nodeCountSharingSeed", Collisions);
			SeedIssues.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSeedNodes", AuditedSeedNodes);
Report.SetNumberField("seedIssueCount", SeedIssues.Num());
Report.SetArrayField("seedIssues", SeedIssues);

Log(f"Audited {AuditedSeedNodes} seed-capable PCG nodes; found {SeedIssues.Num()} disabled or colliding seed configurations.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Inspects UPCGStaticMeshSpawnerSettings entries for high-poly non-Nanite meshes or missing cull distance overrides on scattered props.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * check-pcg-static-mesh-spawner-missing-nanite-cu
 */
/**
 * @begin check-pcg-static-mesh-spawner-missing-nanite-cu
 * @summary Audits static mesh spawner nodes in /Game/PCG to verify Nanite enablement on heavy meshes and explicit ISM cull distances.
 * @topic CodeMode
 */
int32 NonNaniteTriCeiling = 15000;

TArray<FAssetData> PcgAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/PCG"), PcgAssets, true);

FJsonArray SpawnerViolations;
int32 AuditedMeshEntries = 0;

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
		if (Node == nullptr)
		{
			continue;
		}

		UPCGStaticMeshSpawnerSettings Spawner = Cast<UPCGStaticMeshSpawnerSettings>(Node.GetSettings());
		if (Spawner == nullptr || !Spawner.bEnabled)
		{
			continue;
		}

		TArray<FPCGSpawnerMeshAuditEntry> Entries = PcgAudit::GetStaticMeshSpawnerEntries(Spawner);
		for (int32 EntryIdx = 0; EntryIdx < Entries.Num(); ++EntryIdx)
		{
			AuditedMeshEntries += 1;
			bool bHeavyNonNanite = !Entries[EntryIdx].bNaniteEnabled && Entries[EntryIdx].Lod0Triangles > NonNaniteTriCeiling;
			bool bMissingCull = Entries[EntryIdx].EndCullDistance <= 0;

			if (bHeavyNonNanite || bMissingCull)
			{
				FJsonObject Violation;
				Violation.SetStringField("graphPath", Graph.GetPathName());
				Violation.SetStringField("nodeTitle", Node.GetNodeTitle().ToString());
				Violation.SetStringField("meshPath", Entries[EntryIdx].MeshAssetPath);
				Violation.SetNumberField("lod0Triangles", Entries[EntryIdx].Lod0Triangles);
				Violation.SetBoolField("naniteEnabled", Entries[EntryIdx].bNaniteEnabled);
				Violation.SetNumberField("endCullDistance", Entries[EntryIdx].EndCullDistance);
				SpawnerViolations.AddObject(Violation);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshEntries", AuditedMeshEntries);
Report.SetNumberField("violationCount", SpawnerViolations.Num());
Report.SetArrayField("violations", SpawnerViolations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} PCG static mesh spawner entries; {} lack Nanite or end cull distance.", AuditedMeshEntries, SpawnerViolations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

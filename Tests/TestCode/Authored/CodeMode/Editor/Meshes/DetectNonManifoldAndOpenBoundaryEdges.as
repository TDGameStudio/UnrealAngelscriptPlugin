/**
 * @version v1
 * @summary Traverses FMeshDescription edges and connected triangle adjacency to flag non-manifold edges and unintended open boundary holes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * detect-non-manifold-and-open-boundary-edges
 */
/**
 * @begin detect-non-manifold-and-open-boundary-edges
 * @summary Counts incident triangles per edge in LOD0 FMeshDescription to identify non-manifold T-junctions and open seams on solid props.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment/Rocks"), Assets, true);

FJsonArray Findings;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	FMeshDescription MeshDesc = StaticMesh.GetMeshDescription(0);
	if (!MeshDesc.IsValid())
	{
		continue;
	}

	AuditedCount += 1;
	int32 NonManifoldEdges = 0;
	int32 OpenBoundaryEdges = 0;
	int32 IsolatedEdges = 0;

	for (FEdgeID EdgeId : MeshDesc.Edges().GetElementIDs())
	{
		TArray<FTriangleID> ConnectedTris;
		MeshDesc.GetEdgeConnectedTriangles(EdgeId, ConnectedTris);
		int32 IncidentCount = ConnectedTris.Num();

		if (IncidentCount == 0)
		{
			IsolatedEdges += 1;
		}
		else if (IncidentCount == 1)
		{
			OpenBoundaryEdges += 1;
		}
		else if (IncidentCount > 2)
		{
			NonManifoldEdges += 1;
		}
	}

	if (NonManifoldEdges > 0 || OpenBoundaryEdges > 0 || IsolatedEdges > 0)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("nonManifoldEdges", NonManifoldEdges);
		Item.SetNumberField("openBoundaryEdges", OpenBoundaryEdges);
		Item.SetNumberField("isolatedEdges", IsolatedEdges);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSolidMeshes", AuditedCount);
Report.SetNumberField("flaggedCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Checked edge topology on {} solid meshes; found {} with non-manifold or open boundary edges.", AuditedCount, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

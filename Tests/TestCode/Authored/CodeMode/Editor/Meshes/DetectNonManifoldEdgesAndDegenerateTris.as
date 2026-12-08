/**
 * @version v1
 * @summary Audits static mesh topology via GeometryScript to detect non-manifold edges, bowtie vertices, and degenerate zero-area triangles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * detect-non-manifold-edges-and-degenerate-tris
 */
/**
 * @begin detect-non-manifold-edges-and-degenerate-tris
 * @summary Copies candidate StaticMesh assets into UDynamicMesh and inspects FDynamicMesh3 topology metrics for non-manifold edges, bowtie vertices, and tiny degenerate triangles.
 * @topic CodeMode
 */
const float64 DegenerateAreaThresholdCm2 = 0.0001;

TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), MeshAssets, true);

FGeometryScriptCopyMeshFromAssetOptions ReadOpts;
ReadOpts.bApplyBuildSettings = false;

FGeometryScriptMeshReadLOD ReadLod;
ReadLod.LODType = EGeometryScriptLODType::SourceModel;
ReadLod.LODIndex = 0;

int32 AuditedCount = 0;
int32 FlaggedMeshCount = 0;
FJsonArray TopologyIssues;

for (int32 Index = 0; Index < MeshAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(MeshAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	UDynamicMesh WorkMesh = UGeometryScriptLibrary_CreateNewAssetFunctions::CreateTransientDynamicMesh();
	EGeometryScriptOutcomePins Outcome;
	UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshFromStaticMesh(StaticMesh, WorkMesh, ReadOpts, ReadLod, Outcome);
	if (Outcome != EGeometryScriptOutcomePins::Success)
	{
		continue;
	}

	AuditedCount += 1;
	int32 NonManifoldEdges = UGeometryScriptLibrary_MeshQueryFunctions::GetNumNonManifoldEdges(WorkMesh);
	int32 BowtieVertices = UGeometryScriptLibrary_MeshQueryFunctions::GetNumBowtieVertices(WorkMesh);
	int32 DegenerateTris = UGeometryScriptLibrary_MeshQueryFunctions::CountDegenerateTriangles(WorkMesh, DegenerateAreaThresholdCm2);

	if (NonManifoldEdges > 0 || BowtieVertices > 0 || DegenerateTris > 0)
	{
		FlaggedMeshCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "{} topology defects: {} non-manifold edges, {} bowties, {} degenerate tris.", StaticMesh.GetName(), NonManifoldEdges, BowtieVertices, DegenerateTris);

		FJsonObject Entry;
		Entry.SetStringField("assetPath", StaticMesh.GetPathName());
		Entry.SetNumberField("nonManifoldEdges", NonManifoldEdges);
		Entry.SetNumberField("bowtieVertices", BowtieVertices);
		Entry.SetNumberField("degenerateTriangles", DegenerateTris);
		Entry.SetNumberField("totalTriangles", UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(WorkMesh));
		TopologyIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshCount", AuditedCount);
Report.SetNumberField("flaggedMeshCount", FlaggedMeshCount);
Report.SetNumberField("degenerateAreaThresholdCm2", DegenerateAreaThresholdCm2);
Report.SetArrayField("topologyIssues", TopologyIssues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} environment meshes for manifold hygiene; flagged {} with topological defects.", AuditedCount, FlaggedMeshCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Analyzes CAD and Datasmith StaticMesh LOD0 MeshDescriptions to detect degenerate zero-area triangles, high-aspect sliver triangles, and unmerged vertices.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-cad-tessellation-degenerate-sliver
 */
/**
 * @begin check-cad-tessellation-degenerate-sliver
 * @summary Runs MeshAudit::AnalyzeMeshDescription on /Game/CAD/Imported StaticMeshes to quantify CAD NURBS tessellation artifacts and recommend vertex welding.
 * @topic CodeMode
 */
TArray<FAssetData> CadAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/CAD/Imported"), CadAssets, true);

const float32 MaxDegenerateRatio = 0.02f;
const int32 MaxSliverTriangleCount = 250;
int32 MeshesAnalyzed = 0;
int32 TotalDegenerateTris = 0;
int32 TotalSliverTris = 0;
int32 TotalCoincidentVerts = 0;
FJsonArray DirtyMeshes;

for (int32 Index = 0; Index < CadAssets.Num(); ++Index)
{
	FAssetData Asset = CadAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("StaticMesh"))
	{
		continue;
	}

	UStaticMesh Mesh = Cast<UStaticMesh>(Asset.GetAsset());
	if (Mesh == nullptr)
	{
		continue;
	}

	MeshesAnalyzed += 1;
	int32 TotalTris = 0;
	int32 DegenerateTris = 0;
	int32 SliverTris = 0;
	int32 CoincidentVerts = 0;
	MeshAudit::AnalyzeMeshDescription(Mesh, 0, TotalTris, DegenerateTris, SliverTris, CoincidentVerts);

	TotalDegenerateTris += DegenerateTris;
	TotalSliverTris += SliverTris;
	TotalCoincidentVerts += CoincidentVerts;

	float32 DegenRatio = TotalTris > 0 ? float32(DegenerateTris) / float32(TotalTris) : 0.0f;
	if (DegenRatio > MaxDegenerateRatio || SliverTris > MaxSliverTriangleCount || CoincidentVerts > 500)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Hit.SetNumberField("totalTriangles", TotalTris);
		Hit.SetNumberField("degenerateTriangles", DegenerateTris);
		Hit.SetNumberField("degenerateRatio", DegenRatio);
		Hit.SetNumberField("sliverTriangles", SliverTris);
		Hit.SetNumberField("coincidentVertices", CoincidentVerts);
		DirtyMeshes.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("cadMeshesAnalyzed", MeshesAnalyzed);
Report.SetNumberField("flaggedMeshCount", DirtyMeshes.Num());
Report.SetNumberField("totalDegenerateTriangles", TotalDegenerateTris);
Report.SetNumberField("totalSliverTriangles", TotalSliverTris);
Report.SetNumberField("totalCoincidentVertices", TotalCoincidentVerts);
Report.SetArrayField("flaggedMeshes", DirtyMeshes);

if (DirtyMeshes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "CAD tessellation audit flagged {} meshes with {} degenerate and {} sliver triangles.", DirtyMeshes.Num(), TotalDegenerateTris, TotalSliverTris);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "CAD tessellation audit passed across {} StaticMeshes.", MeshesAnalyzed);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

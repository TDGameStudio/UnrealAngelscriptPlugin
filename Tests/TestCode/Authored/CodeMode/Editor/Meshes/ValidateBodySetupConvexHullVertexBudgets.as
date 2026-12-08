/**
 * @version v1
 * @summary Audits UBodySetup::AggGeom convex hull counts and per-hull vertex counts across static meshes to prevent Chaos physics cooking bloat.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * validate-body-setup-convex-hull-vertex-budgets
 */
/**
 * @begin validate-body-setup-convex-hull-vertex-budgets
 * @summary Inspects UStaticMesh::GetBodySetup().AggGeom.ConvexElems for meshes exceeding 16 convex hulls or 32 vertices per convex hull.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

int32 MaxHullCount = 16;
int32 MaxVertsPerHull = 32;
FJsonArray Violations;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	UBodySetup BodySetup = StaticMesh.GetBodySetup();
	if (BodySetup == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	const FKAggregateGeom& AggGeom = BodySetup.AggGeom;
	int32 HullCount = AggGeom.ConvexElems.Num();
	int32 PeakHullVerts = 0;
	int32 TotalConvexVerts = 0;

	for (int32 HullIdx = 0; HullIdx < HullCount; ++HullIdx)
	{
		int32 HullVerts = AggGeom.ConvexElems[HullIdx].VertexData.Num();
		TotalConvexVerts += HullVerts;
		if (HullVerts > PeakHullVerts)
		{
			PeakHullVerts = HullVerts;
		}
	}

	if (HullCount > MaxHullCount || PeakHullVerts > MaxVertsPerHull)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("convexHullCount", HullCount);
		Item.SetNumberField("peakHullVertices", PeakHullVerts);
		Item.SetNumberField("totalConvexVertices", TotalConvexVerts);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("maxHullCount", MaxHullCount);
Report.SetNumberField("maxVertsPerHull", MaxVertsPerHull);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited convex collision hulls on {} static meshes; found {} Chaos vertex/hull budget violations.", AuditedCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

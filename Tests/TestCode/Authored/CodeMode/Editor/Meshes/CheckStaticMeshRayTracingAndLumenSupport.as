/**
 * @version v1
 * @summary Audits static meshes for hardware ray tracing support, Lumen mesh card compatibility, and high-section-count render LODs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-static-mesh-ray-tracing-and-lumen-support
 */
/**
 * @begin check-static-mesh-ray-tracing-and-lumen-support
 * @summary Inspects UStaticMesh::bSupportRayTracing and FStaticMeshRenderData LODResources section counts to identify Lumen/HWRT performance bottlenecks.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Assets, true);

int32 MaxRenderSections = 6;
FJsonArray Findings;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	const FStaticMeshRenderData& RenderData = StaticMesh.GetRenderData();
	if (RenderData.LODResources.Num() == 0)
	{
		continue;
	}

	AuditedCount += 1;
	const FStaticMeshLODResources& Lod0 = RenderData.LODResources[0];
	int32 SectionCount = Lod0.Sections.Num();
	int32 TriangleCount = Lod0.GetNumTriangles();
	bool bSupportsRayTracing = StaticMesh.bSupportRayTracing;
	bool bLargeAsset = StaticMesh.GetBounds().SphereRadius >= 200.0;

	bool bMissingRtOnLargeAsset = bLargeAsset && !bSupportsRayTracing;
	bool bExcessiveSections = SectionCount > MaxRenderSections;

	if (bMissingRtOnLargeAsset || bExcessiveSections)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("lod0Triangles", TriangleCount);
		Item.SetNumberField("lod0RenderSections", SectionCount);
		Item.SetBoolField("supportRayTracing", bSupportsRayTracing);
		Item.SetBoolField("missingRtOnLargeAsset", bMissingRtOnLargeAsset);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited HWRT and render section budgets across {} static meshes; flagged {} assets.", AuditedCount, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

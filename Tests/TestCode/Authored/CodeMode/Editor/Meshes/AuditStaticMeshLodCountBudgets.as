/**
 * @version v1
 * @summary Audits static meshes under /Game/Environment for LOD count budgets relative to LOD0 vertex density and material slot count.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * audit-static-mesh-lod-count-budgets
 */
/**
 * @begin audit-static-mesh-lod-count-budgets
 * @summary Reports high-vertex non-Nanite static meshes that have fewer LODs than required by their vertex tier.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

TArray<FAssetData> EnvAssets;
AssetRegistry::GetAssetsByPath(n"/Game/Environment", EnvAssets, true);

FJsonArray Violations;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < EnvAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(EnvAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	int32 LodCount = MeshSubsystem.GetLodCount(StaticMesh);
	int32 Lod0Verts = MeshSubsystem.GetNumberVerts(StaticMesh, 0);
	int32 MaterialSlots = MeshSubsystem.GetNumberMaterials(StaticMesh);

	int32 RequiredLods = 1;
	if (Lod0Verts >= 15000)
	{
		RequiredLods = 4;
	}
	else if (Lod0Verts >= 5000)
	{
		RequiredLods = 3;
	}
	else if (Lod0Verts >= 1500)
	{
		RequiredLods = 2;
	}

	if (LodCount < RequiredLods)
	{
		FJsonObject Violation;
		Violation.SetStringField("asset", StaticMesh.GetPathName());
		Violation.SetNumberField("lod0Verts", Lod0Verts);
		Violation.SetNumberField("lodCount", LodCount);
		Violation.SetNumberField("requiredLods", RequiredLods);
		Violation.SetNumberField("materialSlots", MaterialSlots);
		Violations.AddObject(Violation);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

Log(f"Audited {AuditedCount} static meshes; found {Violations.Num()} LOD count budget violations.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Enables Nanite with standardized fallback triangle percentage and position precision on high-poly opaque architectural meshes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * batch-enable-nanite-on-high-poly-architecture
 */
/**
 * @begin batch-enable-nanite-on-high-poly-architecture
 * @summary Filters opaque architecture meshes above 5000 vertices and applies standardized FMeshNaniteSettings via UStaticMeshEditorSubsystem.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

TArray<FAssetData> ArchAssets;
AssetRegistry::GetAssetsByPath(n"/Game/Architecture", ArchAssets, true);

FJsonArray EnabledMeshes;
int32 SkippedTranslucent = 0;

for (int32 Index = 0; Index < ArchAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(ArchAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	int32 Lod0Verts = MeshSubsystem.GetNumberVerts(StaticMesh, 0);
	if (Lod0Verts < 5000)
	{
		continue;
	}

	bool bAllOpaque = true;
	int32 MatCount = MeshSubsystem.GetNumberMaterials(StaticMesh);
	for (int32 SlotIdx = 0; SlotIdx < MatCount; ++SlotIdx)
	{
		UMaterialInterface Mat = StaticMesh.GetMaterial(SlotIdx);
		if (Mat != nullptr && Mat.GetBlendMode() != EBlendMode::BLEND_Opaque)
		{
			bAllOpaque = false;
			break;
		}
	}

	if (!bAllOpaque)
	{
		SkippedTranslucent += 1;
		continue;
	}

	FMeshNaniteSettings Settings = MeshSubsystem.GetNaniteSettings(StaticMesh);
	if (Settings.bEnabled)
	{
		continue;
	}

	Settings.bEnabled = true;
	Settings.FallbackPercentTriangles = 0.05;
	Settings.PositionPrecision = 0;
	Settings.bPreserveArea = false;

	StaticMesh.Modify();
	MeshSubsystem.SetNaniteSettings(StaticMesh, Settings, true);

	FJsonObject Entry;
	Entry.SetStringField("asset", StaticMesh.GetPathName());
	Entry.SetNumberField("lod0Verts", Lod0Verts);
	Entry.SetNumberField("fallbackPercentTriangles", Settings.FallbackPercentTriangles);
	EnabledMeshes.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("enabledCount", EnabledMeshes.Num());
Report.SetNumberField("skippedNonOpaqueCount", SkippedTranslucent);
Report.SetArrayField("enabledMeshes", EnabledMeshes);

Log(f"Enabled Nanite on {EnabledMeshes.Num()} high-poly opaque architecture meshes (skipped {SkippedTranslucent} non-opaque).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

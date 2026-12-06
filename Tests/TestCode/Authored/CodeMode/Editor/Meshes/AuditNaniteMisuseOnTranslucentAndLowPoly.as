/**
 * @version v1
 * @summary Audits Nanite-enabled static meshes for misuse on translucent/masked materials or low-vertex geometry where traditional LODs are cheaper.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * audit-nanite-misuse-on-translucent-and-low-poly
 */
/**
 * @begin audit-nanite-misuse-on-translucent-and-low-poly
 * @summary Inspects static meshes for Nanite enabled alongside translucent blend modes, masked materials, or sub-1500 vertex counts.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

TArray<FAssetData> MeshAssets;
AssetRegistry::GetAssetsByPath(n"/Game", MeshAssets, true);

FJsonArray MisuseEntries;
int32 NaniteMeshCount = 0;

for (int32 Index = 0; Index < MeshAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(MeshAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	FMeshNaniteSettings NaniteSettings = MeshSubsystem.GetNaniteSettings(StaticMesh);
	if (!NaniteSettings.bEnabled)
	{
		continue;
	}

	NaniteMeshCount += 1;
	int32 Lod0Verts = MeshSubsystem.GetNumberVerts(StaticMesh, 0);
	int32 MatCount = MeshSubsystem.GetNumberMaterials(StaticMesh);

	bool bHasTranslucent = false;
	bool bHasMasked = false;
	for (int32 SlotIdx = 0; SlotIdx < MatCount; ++SlotIdx)
	{
		UMaterialInterface Mat = StaticMesh.GetMaterial(SlotIdx);
		if (Mat == nullptr)
		{
			continue;
		}

		EBlendMode BlendMode = Mat.GetBlendMode();
		if (BlendMode == EBlendMode::BLEND_Translucent || BlendMode == EBlendMode::BLEND_Additive || BlendMode == EBlendMode::BLEND_Modulate)
		{
			bHasTranslucent = true;
		}
		else if (BlendMode == EBlendMode::BLEND_Masked)
		{
			bHasMasked = true;
		}
	}

	bool bLowPoly = Lod0Verts < 1500;
	if (bHasTranslucent || bHasMasked || bLowPoly)
	{
		FJsonObject Finding;
		Finding.SetStringField("asset", StaticMesh.GetPathName());
		Finding.SetNumberField("lod0Verts", Lod0Verts);
		Finding.SetBoolField("hasTranslucentMaterial", bHasTranslucent);
		Finding.SetBoolField("hasMaskedMaterial", bHasMasked);
		Finding.SetBoolField("belowVertexThreshold", bLowPoly);
		MisuseEntries.AddObject(Finding);
	}
}

FJsonObject Report;
Report.SetNumberField("naniteMeshCount", NaniteMeshCount);
Report.SetNumberField("misuseCount", MisuseEntries.Num());
Report.SetArrayField("misuseEntries", MisuseEntries);

Log(f"Inspected {NaniteMeshCount} Nanite meshes; flagged {MisuseEntries.Num()} translucent, masked, or low-poly candidates.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

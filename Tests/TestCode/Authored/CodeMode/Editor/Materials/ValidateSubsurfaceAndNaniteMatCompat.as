/**
 * @version v1
 * @summary Cross-checks Nanite-enabled static meshes against their assigned materials to flag incompatible blend modes or unbounded World Position Offset.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * validate-subsurface-and-nanite-mat-compat
 */
/**
 * @begin validate-subsurface-and-nanite-mat-compat
 * @summary Inspects Nanite UStaticMesh material slots for translucent blend modes, Pixel Depth Offset, or WPO materials missing disable distances.
 * @topic CodeMode
 */
TArray<FAssetData> Meshes;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), Meshes, true);

FJsonArray Incompatibilities;
int32 NaniteMeshCount = 0;

for (int32 Index = 0; Index < Meshes.Num(); ++Index)
{
	UStaticMesh Mesh = Cast<UStaticMesh>(Meshes[Index].GetAsset());
	if (Mesh == nullptr || !Mesh.NaniteSettings.bEnabled)
	{
		continue;
	}

	NaniteMeshCount += 1;
	TArray<FStaticMaterial> Slots = Mesh.GetStaticMaterials();
	for (int32 SlotIdx = 0; SlotIdx < Slots.Num(); ++SlotIdx)
	{
		UMaterialInterface MatInterface = Slots[SlotIdx].MaterialInterface;
		if (MatInterface == nullptr)
		{
			continue;
		}

		UMaterial BaseMat = MatInterface.GetBaseMaterial();
		if (BaseMat == nullptr)
		{
			continue;
		}

		FMaterialShaderStats Stats = MaterialAudit::GetShaderStats(BaseMat, EShaderPlatform::SP_PCD3D_SM6);
		bool bTranslucent = BaseMat.BlendMode == EBlendMode::BLEND_Translucent || BaseMat.BlendMode == EBlendMode::BLEND_Additive;
		bool bHasPdo = Stats.bUsesPixelDepthOffset;
		bool bUnboundedWpo = Stats.bHasWorldPositionOffset && BaseMat.WorldPositionOffsetDisableDistance <= 0;

		if (bTranslucent || bHasPdo || bUnboundedWpo)
		{
			FJsonObject Entry;
			Entry.SetStringField("meshPath", Mesh.GetPathName());
			Entry.SetNumberField("slotIndex", SlotIdx);
			Entry.SetStringField("materialPath", MatInterface.GetPathName());
			Entry.SetBoolField("isTranslucent", bTranslucent);
			Entry.SetBoolField("usesPixelDepthOffset", bHasPdo);
			Entry.SetBoolField("unboundedWpo", bUnboundedWpo);
			Incompatibilities.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("naniteMeshesAudited", NaniteMeshCount);
Report.SetNumberField("incompatibilityCount", Incompatibilities.Num());
Report.SetArrayField("incompatibilities", Incompatibilities);

if (Incompatibilities.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Nanite material compatibility issues across {} Nanite meshes.", Incompatibilities.Num(), NaniteMeshCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Nanite meshes use compatible materials.", NaniteMeshCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

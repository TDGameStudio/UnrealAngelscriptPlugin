/**
 * @version v1
 * @summary Splices a Saturate node before MP_Opacity and MP_OpacityMask when unclamped Add or Multiply nodes drive transparency outputs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * insert-saturate-after-emissive-and-opacity-multiply
 */
/**
 * @begin insert-saturate-after-emissive-and-opacity-multiply
 * @summary Inspects MP_Opacity and MP_OpacityMask on translucent/masked materials and inserts UMaterialExpressionSaturate after Add/Multiply math roots.
 * @topic CodeMode
 */
TArray<EMaterialProperty> AlphaProps;
AlphaProps.Add(EMaterialProperty::MP_Opacity);
AlphaProps.Add(EMaterialProperty::MP_OpacityMask);

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Assets, true);

FJsonArray PatchedEntries;
int32 AuditedAlphaMaterials = 0;

for (int32 MatIdx = 0; MatIdx < Assets.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Assets[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}
	if (Material.BlendMode != EBlendMode::BLEND_Translucent && Material.BlendMode != EBlendMode::BLEND_Masked)
	{
		continue;
	}

	AuditedAlphaMaterials += 1;
	bool bModified = false;

	for (int32 PropIdx = 0; PropIdx < AlphaProps.Num(); ++PropIdx)
	{
		UMaterialExpression RootExpr = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, AlphaProps[PropIdx]);
		if (RootExpr == nullptr)
		{
			continue;
		}

		bool bUnclampedMath =
			Cast<UMaterialExpressionMultiply>(RootExpr) != nullptr ||
			Cast<UMaterialExpressionAdd>(RootExpr) != nullptr;
		if (!bUnclampedMath)
		{
			continue;
		}

		FString OutPin = UMaterialEditingLibrary::GetMaterialPropertyInputNodeOutputName(Material, AlphaProps[PropIdx]);

		if (!bModified)
		{
			Material.Modify();
			bModified = true;
		}

		UMaterialExpressionSaturate SatNode = Cast<UMaterialExpressionSaturate>(
			UMaterialEditingLibrary::CreateMaterialExpression(
				Material,
				UMaterialExpressionSaturate::StaticClass(),
				RootExpr.MaterialExpressionEditorX + 180,
				RootExpr.MaterialExpressionEditorY));

		UMaterialEditingLibrary::ConnectMaterialExpressions(RootExpr, OutPin, SatNode, "");
		UMaterialEditingLibrary::ConnectMaterialProperty(SatNode, "", AlphaProps[PropIdx]);

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetStringField("property", AlphaProps[PropIdx] == EMaterialProperty::MP_Opacity ? "MP_Opacity" : "MP_OpacityMask");
		Entry.SetStringField("previousNodeClass", RootExpr.GetClass().GetName());
		PatchedEntries.AddObject(Entry);
	}

	if (bModified)
	{
		UMaterialEditingLibrary::RecompileMaterial(Material);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedAlphaMaterials", AuditedAlphaMaterials);
Report.SetNumberField("patchedOutputs", PatchedEntries.Num());
Report.SetArrayField("patches", PatchedEntries);

Log(f"Inserted Saturate guardrails on {PatchedEntries.Num()} opacity outputs across {AuditedAlphaMaterials} translucent/masked materials.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

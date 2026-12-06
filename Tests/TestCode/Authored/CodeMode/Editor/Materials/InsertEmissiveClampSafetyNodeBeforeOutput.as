/**
 * @version v1
 * @summary Inserts an HDR Clamp safety node before MP_EmissiveColor on materials whose emissive chain lacks an output clamp.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * insert-emissive-clamp-safety-node-before-output
 */
/**
 * @begin insert-emissive-clamp-safety-node-before-output
 * @summary Audits MP_EmissiveColor inputs in /Game/Materials and splices a UMaterialExpressionClamp [0, 50] before unclamped emissive outputs.
 * @topic CodeMode
 */
float32 MaxSafeEmissive = 50.0f;
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Assets, true);

FJsonArray PatchedMaterials;
int32 InspectedCount = 0;
int32 AlreadyClampedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Assets[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	InspectedCount += 1;
	UMaterialExpression EmissiveRoot = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_EmissiveColor);
	if (EmissiveRoot == nullptr)
	{
		continue;
	}

	if (Cast<UMaterialExpressionClamp>(EmissiveRoot) != nullptr || Cast<UMaterialExpressionSaturate>(EmissiveRoot) != nullptr)
	{
		AlreadyClampedCount += 1;
		continue;
	}

	FString OutputPinName = UMaterialEditingLibrary::GetMaterialPropertyInputNodeOutputName(Material, EMaterialProperty::MP_EmissiveColor);

	Material.Modify();
	UMaterialExpressionClamp ClampNode = Cast<UMaterialExpressionClamp>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionClamp::StaticClass(),
			EmissiveRoot.MaterialExpressionEditorX + 200,
			EmissiveRoot.MaterialExpressionEditorY));
	ClampNode.MinDefault = 0.0f;
	ClampNode.MaxDefault = MaxSafeEmissive;

	UMaterialEditingLibrary::ConnectMaterialExpressions(EmissiveRoot, OutputPinName, ClampNode, "");
	UMaterialEditingLibrary::ConnectMaterialProperty(ClampNode, "", EMaterialProperty::MP_EmissiveColor);
	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	FJsonObject Entry;
	Entry.SetStringField("materialPath", Material.GetPathName());
	Entry.SetStringField("previousEmissiveRoot", EmissiveRoot.GetClass().GetName());
	Entry.SetStringField("preservedOutputPin", OutputPinName);
	Entry.SetNumberField("clampMax", MaxSafeEmissive);
	PatchedMaterials.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("inspectedMaterials", InspectedCount);
Report.SetNumberField("alreadyClampedCount", AlreadyClampedCount);
Report.SetNumberField("patchedCount", PatchedMaterials.Num());
Report.SetNumberField("maxSafeEmissive", MaxSafeEmissive);
Report.SetArrayField("patched", PatchedMaterials);

Log(f"Inserted HDR emissive Clamp [0, {MaxSafeEmissive}] into {PatchedMaterials.Num()} materials ({AlreadyClampedCount} already clamped).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

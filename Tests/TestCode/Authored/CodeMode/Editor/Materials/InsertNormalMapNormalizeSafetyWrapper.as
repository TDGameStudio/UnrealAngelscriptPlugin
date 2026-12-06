/**
 * @version v1
 * @summary Inserts a Normalize expression before MP_Normal when math nodes feed the normal output directly without re-normalization.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * insert-normal-map-normalize-safety-wrapper
 */
/**
 * @begin insert-normal-map-normalize-safety-wrapper
 * @summary Inspects MP_Normal upstream nodes and splices UMaterialExpressionNormalize after Add, Multiply, or LinearInterpolate math outputs.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Assets, true);

FJsonArray NormalizedMaterials;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Assets[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	UMaterialExpression NormalRoot = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_Normal);
	if (NormalRoot == nullptr)
	{
		continue;
	}

	bool bNeedsNormalize =
		Cast<UMaterialExpressionAdd>(NormalRoot) != nullptr ||
		Cast<UMaterialExpressionMultiply>(NormalRoot) != nullptr ||
		Cast<UMaterialExpressionLinearInterpolate>(NormalRoot) != nullptr;
	if (!bNeedsNormalize)
	{
		continue;
	}

	FString OutputPin = UMaterialEditingLibrary::GetMaterialPropertyInputNodeOutputName(Material, EMaterialProperty::MP_Normal);

	Material.Modify();
	UMaterialExpressionNormalize NormalizeNode = Cast<UMaterialExpressionNormalize>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionNormalize::StaticClass(),
			NormalRoot.MaterialExpressionEditorX + 180,
			NormalRoot.MaterialExpressionEditorY));

	UMaterialEditingLibrary::ConnectMaterialExpressions(NormalRoot, OutputPin, NormalizeNode, "");
	UMaterialEditingLibrary::ConnectMaterialProperty(NormalizeNode, "", EMaterialProperty::MP_Normal);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	FJsonObject Entry;
	Entry.SetStringField("materialPath", Material.GetPathName());
	Entry.SetStringField("mathNodeClass", NormalRoot.GetClass().GetName());
	Entry.SetStringField("preservedPin", OutputPin);
	NormalizedMaterials.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedCount);
Report.SetNumberField("normalizedCount", NormalizedMaterials.Num());
Report.SetArrayField("materials", NormalizedMaterials);

Log(f"Inserted Normalize safety wrapper before MP_Normal on {NormalizedMaterials.Num()} of {AuditedCount} audited materials.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

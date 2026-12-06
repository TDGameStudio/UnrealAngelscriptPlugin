/**
 * @version v1
 * @summary Inserts a gamma Power(2.2) correction node before MP_BaseColor on materials driven directly by VertexColor without linear conversion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * insert-gamma-power-correction-before-base-color
 */
/**
 * @begin insert-gamma-power-correction-before-base-color
 * @summary Finds materials where UMaterialExpressionVertexColor feeds MP_BaseColor directly and splices a Power(2.2) linear-space correction node.
 * @topic CodeMode
 */
float32 GammaExponent = 2.2f;
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Assets, true);

FJsonArray CorrectedList;
int32 AuditedMaterials = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Assets[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedMaterials += 1;
	UMaterialExpression BaseColorRoot = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_BaseColor);
	UMaterialExpressionVertexColor VertexColorNode = Cast<UMaterialExpressionVertexColor>(BaseColorRoot);
	if (VertexColorNode == nullptr)
	{
		continue;
	}

	FString OutPin = UMaterialEditingLibrary::GetMaterialPropertyInputNodeOutputName(Material, EMaterialProperty::MP_BaseColor);

	Material.Modify();
	UMaterialExpressionPower GammaPower = Cast<UMaterialExpressionPower>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionPower::StaticClass(),
			VertexColorNode.MaterialExpressionEditorX + 200,
			VertexColorNode.MaterialExpressionEditorY));
	GammaPower.ConstExponent = GammaExponent;

	UMaterialEditingLibrary::ConnectMaterialExpressions(VertexColorNode, OutPin, GammaPower, "Base");
	UMaterialEditingLibrary::ConnectMaterialProperty(GammaPower, "", EMaterialProperty::MP_BaseColor);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	FJsonObject Entry;
	Entry.SetStringField("materialPath", Material.GetPathName());
	Entry.SetStringField("vertexColorPin", OutPin);
	Entry.SetNumberField("gammaExponent", GammaExponent);
	CorrectedList.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedMaterials);
Report.SetNumberField("correctedMaterials", CorrectedList.Num());
Report.SetNumberField("gammaExponent", GammaExponent);
Report.SetArrayField("corrected", CorrectedList);

Log(f"Inserted Power({GammaExponent}) gamma correction before MP_BaseColor on {CorrectedList.Num()} vertex-color materials.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

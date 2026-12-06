/**
 * @version v1
 * @summary Wraps active WorldPositionOffset graphs in a QualitySwitch so Low quality disables vertex displacement with a zero vector.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * wrap-world-position-offset-in-quality-switch
 */
/**
 * @begin wrap-world-position-offset-in-quality-switch
 * @summary Inspects MP_WorldPositionOffset across /Game/Materials and splices a UMaterialExpressionQualitySwitch disabling WPO on Low quality.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Assets, true);

FJsonArray WrappedMaterials;
int32 AuditedWpoCount = 0;
int32 AlreadySwitchedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Assets[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	UMaterialExpression WpoRoot = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_WorldPositionOffset);
	if (WpoRoot == nullptr)
	{
		continue;
	}

	AuditedWpoCount += 1;
	if (Cast<UMaterialExpressionQualitySwitch>(WpoRoot) != nullptr)
	{
		AlreadySwitchedCount += 1;
		continue;
	}

	FString OutputPin = UMaterialEditingLibrary::GetMaterialPropertyInputNodeOutputName(Material, EMaterialProperty::MP_WorldPositionOffset);

	Material.Modify();
	UMaterialExpressionConstant3Vector ZeroOffset = Cast<UMaterialExpressionConstant3Vector>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionConstant3Vector::StaticClass(),
			WpoRoot.MaterialExpressionEditorX,
			WpoRoot.MaterialExpressionEditorY + 140));
	ZeroOffset.Constant = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);

	UMaterialExpressionQualitySwitch QualitySwitch = Cast<UMaterialExpressionQualitySwitch>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionQualitySwitch::StaticClass(),
			WpoRoot.MaterialExpressionEditorX + 240,
			WpoRoot.MaterialExpressionEditorY));

	UMaterialEditingLibrary::ConnectMaterialExpressions(WpoRoot, OutputPin, QualitySwitch, "Default");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ZeroOffset, "", QualitySwitch, "Low");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WpoRoot, OutputPin, QualitySwitch, "Medium");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WpoRoot, OutputPin, QualitySwitch, "High");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WpoRoot, OutputPin, QualitySwitch, "Epic");
	UMaterialEditingLibrary::ConnectMaterialProperty(QualitySwitch, "", EMaterialProperty::MP_WorldPositionOffset);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	FJsonObject Entry;
	Entry.SetStringField("materialPath", Material.GetPathName());
	Entry.SetStringField("originalWpoRoot", WpoRoot.GetClass().GetName());
	WrappedMaterials.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedWpoMaterials", AuditedWpoCount);
Report.SetNumberField("alreadyQualitySwitched", AlreadySwitchedCount);
Report.SetNumberField("wrappedCount", WrappedMaterials.Num());
Report.SetArrayField("wrappedMaterials", WrappedMaterials);

Log(f"Wrapped {WrappedMaterials.Num()} active WPO materials in QualitySwitch (Low=Zero, {AlreadySwitchedCount} already wrapped).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

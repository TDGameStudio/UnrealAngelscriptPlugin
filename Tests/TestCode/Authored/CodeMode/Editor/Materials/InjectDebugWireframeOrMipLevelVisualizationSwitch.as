/**
 * @version v1
 * @summary Injects a bDebugTexelDensity StaticSwitchParameter before MP_BaseColor to toggle a procedural UV Frac debug visualization on master materials.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * inject-debug-wireframe-or-mip-level-visualization-switch
 */
/**
 * @begin inject-debug-wireframe-or-mip-level-visualization-switch
 * @summary Wraps MP_BaseColor on /Game/Materials/Master assets with a bDebugTexelDensity StaticSwitchParameter switching to a tiled UV Frac overlay.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials/Master", Assets, true);

FJsonArray InjectedMaterials;
int32 AuditedCount = 0;
int32 AlreadyHasSwitch = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Assets[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	UMaterialExpression BaseColorRoot = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_BaseColor);
	if (BaseColorRoot == nullptr)
	{
		continue;
	}

	UMaterialExpressionStaticSwitchParameter ExistingSwitch = Cast<UMaterialExpressionStaticSwitchParameter>(BaseColorRoot);
	if (ExistingSwitch != nullptr && ExistingSwitch.ParameterName == n"bDebugTexelDensity")
	{
		AlreadyHasSwitch += 1;
		continue;
	}

	FString OutPin = UMaterialEditingLibrary::GetMaterialPropertyInputNodeOutputName(Material, EMaterialProperty::MP_BaseColor);

	Material.Modify();
	UMaterialExpressionTextureCoordinate UvNode = Cast<UMaterialExpressionTextureCoordinate>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionTextureCoordinate::StaticClass(),
			BaseColorRoot.MaterialExpressionEditorX - 240,
			BaseColorRoot.MaterialExpressionEditorY + 220));
	UvNode.UTiling = 8.0f;
	UvNode.VTiling = 8.0f;

	UMaterialExpressionFrac UvFrac = Cast<UMaterialExpressionFrac>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionFrac::StaticClass(),
			BaseColorRoot.MaterialExpressionEditorX - 40,
			BaseColorRoot.MaterialExpressionEditorY + 220));
	UMaterialEditingLibrary::ConnectMaterialExpressions(UvNode, "", UvFrac, "");

	UMaterialExpressionConstant ZeroBlue = Cast<UMaterialExpressionConstant>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionConstant::StaticClass(),
			BaseColorRoot.MaterialExpressionEditorX - 40,
			BaseColorRoot.MaterialExpressionEditorY + 320));
	ZeroBlue.R = 0.15f;

	UMaterialExpressionAppendVector DebugRgb = Cast<UMaterialExpressionAppendVector>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionAppendVector::StaticClass(),
			BaseColorRoot.MaterialExpressionEditorX + 120,
			BaseColorRoot.MaterialExpressionEditorY + 240));
	UMaterialEditingLibrary::ConnectMaterialExpressions(UvFrac, "", DebugRgb, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ZeroBlue, "", DebugRgb, "B");

	UMaterialExpressionStaticSwitchParameter DebugSwitch = Cast<UMaterialExpressionStaticSwitchParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionStaticSwitchParameter::StaticClass(),
			BaseColorRoot.MaterialExpressionEditorX + 300,
			BaseColorRoot.MaterialExpressionEditorY));
	DebugSwitch.ParameterName = n"bDebugTexelDensity";
	DebugSwitch.DefaultValue = false;
	DebugSwitch.Group = n"Debug";

	UMaterialEditingLibrary::ConnectMaterialExpressions(DebugRgb, "", DebugSwitch, "True");
	UMaterialEditingLibrary::ConnectMaterialExpressions(BaseColorRoot, OutPin, DebugSwitch, "False");
	UMaterialEditingLibrary::ConnectMaterialProperty(DebugSwitch, "", EMaterialProperty::MP_BaseColor);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	FJsonObject Entry;
	Entry.SetStringField("materialPath", Material.GetPathName());
	Entry.SetStringField("switchParameter", "bDebugTexelDensity");
	Entry.SetStringField("previousBaseColorNode", BaseColorRoot.GetClass().GetName());
	InjectedMaterials.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedMasterMaterials", AuditedCount);
Report.SetNumberField("alreadyInjectedCount", AlreadyHasSwitch);
Report.SetNumberField("injectedCount", InjectedMaterials.Num());
Report.SetArrayField("injected", InjectedMaterials);

Log(f"Injected bDebugTexelDensity StaticSwitchParameter into {InjectedMaterials.Num()} master materials.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

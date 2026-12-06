/**
 * @version v1
 * @summary Wraps translucent material Refraction branches inside a StaticSwitchParameter so instances can disable refraction with an IOR 1.0 fallback.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * wrap-refraction-branch-in-static-switch-parameter
 */
/**
 * @begin wrap-refraction-branch-in-static-switch-parameter
 * @summary Inspects BLEND_Translucent materials driving MP_Refraction and splices a bEnableRefraction StaticSwitchParameter with 1.0 fallback.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Assets, true);

FJsonArray WrappedEntries;
int32 InspectedTranslucent = 0;
int32 AlreadyParameterized = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Assets[Index].GetAsset());
	if (Material == nullptr || Material.BlendMode != EBlendMode::BLEND_Translucent)
	{
		continue;
	}

	InspectedTranslucent += 1;
	UMaterialExpression RefractRoot = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_Refraction);
	if (RefractRoot == nullptr)
	{
		continue;
	}

	if (Cast<UMaterialExpressionStaticSwitchParameter>(RefractRoot) != nullptr)
	{
		AlreadyParameterized += 1;
		continue;
	}

	FString OutputPin = UMaterialEditingLibrary::GetMaterialPropertyInputNodeOutputName(Material, EMaterialProperty::MP_Refraction);

	Material.Modify();
	UMaterialExpressionConstant IdentityIor = Cast<UMaterialExpressionConstant>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionConstant::StaticClass(),
			RefractRoot.MaterialExpressionEditorX,
			RefractRoot.MaterialExpressionEditorY + 120));
	IdentityIor.R = 1.0f;

	UMaterialExpressionStaticSwitchParameter SwitchParam = Cast<UMaterialExpressionStaticSwitchParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionStaticSwitchParameter::StaticClass(),
			RefractRoot.MaterialExpressionEditorX + 240,
			RefractRoot.MaterialExpressionEditorY));
	SwitchParam.ParameterName = n"bEnableRefraction";
	SwitchParam.DefaultValue = true;
	SwitchParam.Group = n"Optimization";

	UMaterialEditingLibrary::ConnectMaterialExpressions(RefractRoot, OutputPin, SwitchParam, "True");
	UMaterialEditingLibrary::ConnectMaterialExpressions(IdentityIor, "", SwitchParam, "False");
	UMaterialEditingLibrary::ConnectMaterialProperty(SwitchParam, "", EMaterialProperty::MP_Refraction);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	FJsonObject Entry;
	Entry.SetStringField("materialPath", Material.GetPathName());
	Entry.SetStringField("previousRefractionRoot", RefractRoot.GetClass().GetName());
	Entry.SetStringField("switchParameter", "bEnableRefraction");
	WrappedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("inspectedTranslucentMaterials", InspectedTranslucent);
Report.SetNumberField("alreadyParameterizedCount", AlreadyParameterized);
Report.SetNumberField("wrappedCount", WrappedEntries.Num());
Report.SetArrayField("wrapped", WrappedEntries);

Log(f"Wrapped {WrappedEntries.Num()} translucent refraction graphs in bEnableRefraction StaticSwitchParameter.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

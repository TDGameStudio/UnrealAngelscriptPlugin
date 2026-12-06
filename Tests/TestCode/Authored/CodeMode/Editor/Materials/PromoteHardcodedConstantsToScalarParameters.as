/**
 * @version v1
 * @summary Auto-promotes hardcoded Constant expressions feeding Roughness, Metallic, Specular, or AmbientOcclusion into named ScalarParameter nodes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * promote-hardcoded-constants-to-scalar-parameters
 */
/**
 * @begin promote-hardcoded-constants-to-scalar-parameters
 * @summary Replaces raw UMaterialExpressionConstant nodes wired directly into scalar PBR properties with grouped UMaterialExpressionScalarParameter nodes.
 * @topic CodeMode
 */
TArray<EMaterialProperty> ScalarProps;
TArray<FName> ParamNames;
ScalarProps.Add(EMaterialProperty::MP_Roughness);
ParamNames.Add(n"Roughness");
ScalarProps.Add(EMaterialProperty::MP_Metallic);
ParamNames.Add(n"Metallic");
ScalarProps.Add(EMaterialProperty::MP_Specular);
ParamNames.Add(n"Specular");
ScalarProps.Add(EMaterialProperty::MP_AmbientOcclusion);
ParamNames.Add(n"AmbientOcclusion");

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Assets, true);

FJsonArray PromotedEntries;
int32 TotalPromoted = 0;

for (int32 MatIdx = 0; MatIdx < Assets.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Assets[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	int32 MaterialPromotions = 0;
	for (int32 PropIdx = 0; PropIdx < ScalarProps.Num(); ++PropIdx)
	{
		UMaterialExpression RootNode = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, ScalarProps[PropIdx]);
		UMaterialExpressionConstant RawConst = Cast<UMaterialExpressionConstant>(RootNode);
		if (RawConst == nullptr)
		{
			continue;
		}

		if (MaterialPromotions == 0)
		{
			Material.Modify();
		}

		float32 PreservedValue = RawConst.R;
		int32 PosX = RawConst.MaterialExpressionEditorX;
		int32 PosY = RawConst.MaterialExpressionEditorY;

		UMaterialExpressionScalarParameter ScalarParam = Cast<UMaterialExpressionScalarParameter>(
			UMaterialEditingLibrary::CreateMaterialExpression(
				Material,
				UMaterialExpressionScalarParameter::StaticClass(),
				PosX,
				PosY));
		ScalarParam.ParameterName = ParamNames[PropIdx];
		ScalarParam.DefaultValue = PreservedValue;
		ScalarParam.Group = n"SurfaceParameters";

		UMaterialEditingLibrary::ConnectMaterialProperty(ScalarParam, "", ScalarProps[PropIdx]);
		UMaterialEditingLibrary::DeleteMaterialExpression(Material, RawConst);

		MaterialPromotions += 1;
		TotalPromoted += 1;

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetStringField("parameterName", f"{ParamNames[PropIdx]}");
		Entry.SetNumberField("preservedValue", PreservedValue);
		PromotedEntries.AddObject(Entry);
	}

	if (MaterialPromotions > 0)
	{
		UMaterialEditingLibrary::RecompileMaterial(Material);
	}
}

FJsonObject Report;
Report.SetNumberField("totalPromotedConstants", TotalPromoted);
Report.SetArrayField("promotions", PromotedEntries);

Log(f"Promoted {TotalPromoted} hardcoded scalar Constant nodes into named ScalarParameter nodes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

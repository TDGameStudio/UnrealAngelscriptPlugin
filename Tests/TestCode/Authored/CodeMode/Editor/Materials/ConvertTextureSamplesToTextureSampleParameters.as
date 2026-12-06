/**
 * @version v1
 * @summary Converts raw TextureSample nodes feeding BaseColor, Normal, or Roughness in master materials into named TextureSampleParameter2D nodes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * convert-texture-samples-to-texture-sample-parameters
 */
/**
 * @begin convert-texture-samples-to-texture-sample-parameters
 * @summary Replaces non-parameterized UMaterialExpressionTextureSample roots on BaseColor, Normal, and Roughness with TextureSampleParameter2D preserving texture and sampler settings.
 * @topic CodeMode
 */
TArray<EMaterialProperty> TargetProps;
TArray<FName> TargetParamNames;
TargetProps.Add(EMaterialProperty::MP_BaseColor);
TargetParamNames.Add(n"BaseColorTexture");
TargetProps.Add(EMaterialProperty::MP_Normal);
TargetParamNames.Add(n"NormalTexture");
TargetProps.Add(EMaterialProperty::MP_Roughness);
TargetParamNames.Add(n"RoughnessTexture");

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials/Master", Assets, true);

FJsonArray ConvertedList;
int32 TotalConverted = 0;

for (int32 MatIdx = 0; MatIdx < Assets.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Assets[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	bool bModified = false;
	for (int32 PropIdx = 0; PropIdx < TargetProps.Num(); ++PropIdx)
	{
		UMaterialExpression RootExpr = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, TargetProps[PropIdx]);
		if (RootExpr == nullptr || Cast<UMaterialExpressionTextureSampleParameter2D>(RootExpr) != nullptr)
		{
			continue;
		}

		UMaterialExpressionTextureSample RawSample = Cast<UMaterialExpressionTextureSample>(RootExpr);
		if (RawSample == nullptr)
		{
			continue;
		}

		FString OutPin = UMaterialEditingLibrary::GetMaterialPropertyInputNodeOutputName(Material, TargetProps[PropIdx]);
		TArray<UMaterialExpression> UpstreamInputs = UMaterialEditingLibrary::GetInputsForMaterialExpression(Material, RawSample);

		if (!bModified)
		{
			Material.Modify();
			bModified = true;
		}

		UMaterialExpressionTextureSampleParameter2D ParamSample = Cast<UMaterialExpressionTextureSampleParameter2D>(
			UMaterialEditingLibrary::CreateMaterialExpression(
				Material,
				UMaterialExpressionTextureSampleParameter2D::StaticClass(),
				RawSample.MaterialExpressionEditorX,
				RawSample.MaterialExpressionEditorY));
		ParamSample.ParameterName = TargetParamNames[PropIdx];
		ParamSample.Group = n"Textures";
		ParamSample.Texture = RawSample.Texture;
		ParamSample.SamplerType = RawSample.SamplerType;
		ParamSample.SamplerSource = RawSample.SamplerSource;

		if (UpstreamInputs.Num() > 0 && UpstreamInputs[0] != nullptr)
		{
			UMaterialEditingLibrary::ConnectMaterialExpressions(UpstreamInputs[0], "", ParamSample, "UVs");
		}

		UMaterialEditingLibrary::ConnectMaterialProperty(ParamSample, OutPin, TargetProps[PropIdx]);
		UMaterialEditingLibrary::DeleteMaterialExpression(Material, RawSample);
		TotalConverted += 1;

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetStringField("parameterName", f"{TargetParamNames[PropIdx]}");
		Entry.SetStringField("preservedPin", OutPin);
		Entry.SetStringField("texturePath", ParamSample.Texture != nullptr ? ParamSample.Texture.GetPathName() : "None");
		ConvertedList.AddObject(Entry);
	}

	if (bModified)
	{
		UMaterialEditingLibrary::RecompileMaterial(Material);
	}
}

FJsonObject Report;
Report.SetNumberField("totalConvertedTextureSamples", TotalConverted);
Report.SetArrayField("conversions", ConvertedList);

Log(f"Converted {TotalConverted} raw TextureSample nodes to TextureSampleParameter2D across master materials.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

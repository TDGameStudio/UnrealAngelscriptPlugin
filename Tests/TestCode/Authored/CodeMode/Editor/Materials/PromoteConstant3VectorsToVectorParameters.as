/**
 * @version v1
 * @summary Auto-promotes hardcoded Constant3Vector nodes wired into BaseColor or EmissiveColor into named VectorParameter nodes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * promote-constant3vectors-to-vector-parameters
 */
/**
 * @begin promote-constant3vectors-to-vector-parameters
 * @summary Replaces UMaterialExpressionConstant3Vector nodes directly driving MP_BaseColor or MP_EmissiveColor with grouped VectorParameter nodes.
 * @topic CodeMode
 */
TArray<EMaterialProperty> ColorProps;
TArray<FName> ColorParamNames;
ColorProps.Add(EMaterialProperty::MP_BaseColor);
ColorParamNames.Add(n"BaseColorTint");
ColorProps.Add(EMaterialProperty::MP_EmissiveColor);
ColorParamNames.Add(n"EmissiveColorTint");

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Assets, true);

FJsonArray PromotedList;
int32 ConvertedCount = 0;

for (int32 MatIdx = 0; MatIdx < Assets.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Assets[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	bool bModified = false;
	for (int32 PropIdx = 0; PropIdx < ColorProps.Num(); ++PropIdx)
	{
		UMaterialExpression RootNode = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, ColorProps[PropIdx]);
		UMaterialExpressionConstant3Vector RawColor = Cast<UMaterialExpressionConstant3Vector>(RootNode);
		if (RawColor == nullptr)
		{
			continue;
		}

		if (!bModified)
		{
			Material.Modify();
			bModified = true;
		}

		FLinearColor SavedColor = RawColor.Constant;
		UMaterialExpressionVectorParameter VecParam = Cast<UMaterialExpressionVectorParameter>(
			UMaterialEditingLibrary::CreateMaterialExpression(
				Material,
				UMaterialExpressionVectorParameter::StaticClass(),
				RawColor.MaterialExpressionEditorX,
				RawColor.MaterialExpressionEditorY));
		VecParam.ParameterName = ColorParamNames[PropIdx];
		VecParam.DefaultValue = SavedColor;
		VecParam.Group = n"ColorParameters";

		UMaterialEditingLibrary::ConnectMaterialProperty(VecParam, "RGB", ColorProps[PropIdx]);
		UMaterialEditingLibrary::DeleteMaterialExpression(Material, RawColor);
		ConvertedCount += 1;

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetStringField("parameterName", f"{ColorParamNames[PropIdx]}");
		Entry.SetNumberField("r", SavedColor.R);
		Entry.SetNumberField("g", SavedColor.G);
		Entry.SetNumberField("b", SavedColor.B);
		PromotedList.AddObject(Entry);
	}

	if (bModified)
	{
		UMaterialEditingLibrary::RecompileMaterial(Material);
	}
}

FJsonObject Report;
Report.SetNumberField("convertedConstant3Vectors", ConvertedCount);
Report.SetArrayField("conversions", PromotedList);

Log(f"Promoted {ConvertedCount} hardcoded Constant3Vector nodes to named VectorParameter expressions.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

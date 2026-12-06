/**
 * @version v1
 * @summary Builds a weather-reactive material driven by a Material Parameter Collection for global wetness darkening and top-facing snow accumulation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-mpc-global-wetness-snow-driver-material
 */
/**
 * @begin build-mpc-global-wetness-snow-driver-material
 * @summary Constructs a UMaterial sampling UMaterialExpressionCollectionParameter WetnessAmount and SnowCoverage to modulate BaseColor and Roughness.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/Weather";
FString AssetName = "M_Weather_MpcWetnessSnow";
UMaterialParameterCollection WeatherMpc = Cast<UMaterialParameterCollection>(
	UEditorAssetSubsystem::Get().LoadAsset("/Game/Materials/MPC_GlobalWeather"));
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create MPC weather material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Opaque;
	Material.SetShadingModel(EMaterialShadingModel::MSM_DefaultLit);

	UMaterialExpressionCollectionParameter WetnessParam = Cast<UMaterialExpressionCollectionParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionCollectionParameter::StaticClass(), -1020, 80));
	WetnessParam.Collection = WeatherMpc;
	WetnessParam.ParameterName = n"GlobalWetness";

	UMaterialExpressionCollectionParameter SnowCoverageParam = Cast<UMaterialExpressionCollectionParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionCollectionParameter::StaticClass(), -1020, 320));
	SnowCoverageParam.Collection = WeatherMpc;
	SnowCoverageParam.ParameterName = n"GlobalSnowCoverage";

	UMaterialExpressionVectorParameter DryBaseColor = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -1020, -280));
	DryBaseColor.ParameterName = n"DryBaseColor";
	DryBaseColor.DefaultValue = FLinearColor(0.32f, 0.28f, 0.24f, 1.0f);
	DryBaseColor.Group = n"Surface";

	UMaterialExpressionMultiply WetDarkenedColor = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -760, -180));
	WetDarkenedColor.ConstB = 0.45f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(DryBaseColor, "RGB", WetDarkenedColor, "A");

	UMaterialExpressionLinearInterpolate WetColorLerp = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -540, -220));
	UMaterialEditingLibrary::ConnectMaterialExpressions(DryBaseColor, "RGB", WetColorLerp, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WetDarkenedColor, "", WetColorLerp, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WetnessParam, "", WetColorLerp, "Alpha");

	UMaterialExpressionVertexNormalWS VertexNormal = Cast<UMaterialExpressionVertexNormalWS>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVertexNormalWS::StaticClass(), -1020, 480));
	UMaterialExpressionComponentMask UpDot = Cast<UMaterialExpressionComponentMask>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionComponentMask::StaticClass(), -800, 480));
	UpDot.R = false;
	UpDot.G = false;
	UpDot.B = true;
	UMaterialEditingLibrary::ConnectMaterialExpressions(VertexNormal, "", UpDot, "");

	UMaterialExpressionMultiply SnowMaskRaw = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -600, 400));
	UMaterialEditingLibrary::ConnectMaterialExpressions(UpDot, "", SnowMaskRaw, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(SnowCoverageParam, "", SnowMaskRaw, "B");

	UMaterialExpressionSaturate SnowMask = Cast<UMaterialExpressionSaturate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSaturate::StaticClass(), -420, 400));
	UMaterialEditingLibrary::ConnectMaterialExpressions(SnowMaskRaw, "", SnowMask, "");

	UMaterialExpressionVectorParameter SnowColor = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -540, -40));
	SnowColor.ParameterName = n"SnowAlbedo";
	SnowColor.DefaultValue = FLinearColor(0.88f, 0.92f, 0.96f, 1.0f);
	SnowColor.Group = n"Weather";

	UMaterialExpressionLinearInterpolate FinalColor = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -200, -140));
	UMaterialEditingLibrary::ConnectMaterialExpressions(WetColorLerp, "", FinalColor, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(SnowColor, "RGB", FinalColor, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(SnowMask, "", FinalColor, "Alpha");
	UMaterialEditingLibrary::ConnectMaterialProperty(FinalColor, "", EMaterialProperty::MP_BaseColor);

	UMaterialExpressionScalarParameter DryRoughness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -760, 120));
	DryRoughness.ParameterName = n"DryRoughness";
	DryRoughness.DefaultValue = 0.78f;
	DryRoughness.Group = n"Surface";

	UMaterialExpressionScalarParameter WetRoughness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -760, 220));
	WetRoughness.ParameterName = n"WetRoughness";
	WetRoughness.DefaultValue = 0.12f;
	WetRoughness.Group = n"Weather";

	UMaterialExpressionLinearInterpolate WetRoughLerp = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -460, 140));
	UMaterialEditingLibrary::ConnectMaterialExpressions(DryRoughness, "", WetRoughLerp, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WetRoughness, "", WetRoughLerp, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WetnessParam, "", WetRoughLerp, "Alpha");

	UMaterialExpressionLinearInterpolate FinalRoughness = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -200, 200));
	FinalRoughness.ConstB = 0.65f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(WetRoughLerp, "", FinalRoughness, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(SnowMask, "", FinalRoughness, "Alpha");
	UMaterialEditingLibrary::ConnectMaterialProperty(FinalRoughness, "", EMaterialProperty::MP_Roughness);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetBoolField("mpcBound", WeatherMpc != nullptr);
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created MPC global wetness/snow material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

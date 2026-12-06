/**
 * @version v1
 * @summary Builds a two-sided masked foliage material with subsurface leaf tint and vertex-weighted wind World Position Offset animation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-masked-foliage-wind-wpo-material
 */
/**
 * @begin build-masked-foliage-wind-wpo-material
 * @summary Constructs a BLEND_Masked MSM_TwoSidedFoliage UMaterial with opacity mask, subsurface color, and Sine-driven wind WPO masked by VertexColor.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/Foliage";
FString AssetName = "M_Foliage_WindMasked";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create foliage material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Masked;
	Material.SetShadingModel(EMaterialShadingModel::MSM_TwoSidedFoliage);
	Material.TwoSided = true;
	Material.OpacityMaskClipValue = 0.35f;

	UMaterialExpressionTextureSampleParameter2D LeafTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -720, -320));
	LeafTex.ParameterName = n"LeafAlbedoAlpha";
	LeafTex.Group = n"FoliageSurface";
	LeafTex.SamplerSource = ESamplerSourceMode::SSM_Clamp_WorldGroupSettings;

	UMaterialEditingLibrary::ConnectMaterialProperty(LeafTex, "RGB", EMaterialProperty::MP_BaseColor);
	UMaterialEditingLibrary::ConnectMaterialProperty(LeafTex, "A", EMaterialProperty::MP_OpacityMask);

	UMaterialExpressionVectorParameter SubsurfaceTint = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -520, -80));
	SubsurfaceTint.ParameterName = n"SubsurfaceTint";
	SubsurfaceTint.DefaultValue = FLinearColor(0.32f, 0.58f, 0.14f, 1.0f);
	SubsurfaceTint.Group = n"FoliageSurface";

	UMaterialExpressionMultiply SubsurfaceOut = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -240, -120));
	UMaterialEditingLibrary::ConnectMaterialExpressions(LeafTex, "RGB", SubsurfaceOut, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(SubsurfaceTint, "RGB", SubsurfaceOut, "B");
	UMaterialEditingLibrary::ConnectMaterialProperty(SubsurfaceOut, "", EMaterialProperty::MP_SubsurfaceColor);

	UMaterialExpressionScalarParameter LeafRoughness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -240, 20));
	LeafRoughness.ParameterName = n"LeafRoughness";
	LeafRoughness.DefaultValue = 0.55f;
	LeafRoughness.Group = n"FoliageSurface";
	UMaterialEditingLibrary::ConnectMaterialProperty(LeafRoughness, "", EMaterialProperty::MP_Roughness);

	UMaterialExpressionTime TimeNode = Cast<UMaterialExpressionTime>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTime::StaticClass(), -1320, 220));
	UMaterialExpressionScalarParameter WindSpeed = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1320, 320));
	WindSpeed.ParameterName = n"WindSpeed";
	WindSpeed.DefaultValue = 1.6f;
	WindSpeed.Group = n"WindWPO";

	UMaterialExpressionMultiply WindTime = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -1100, 260));
	UMaterialEditingLibrary::ConnectMaterialExpressions(TimeNode, "", WindTime, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WindSpeed, "", WindTime, "B");

	UMaterialExpressionWorldPosition WorldPos = Cast<UMaterialExpressionWorldPosition>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionWorldPosition::StaticClass(), -1320, 440));
	UMaterialExpressionComponentMask WorldX = Cast<UMaterialExpressionComponentMask>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionComponentMask::StaticClass(), -1100, 440));
	WorldX.R = true;
	WorldX.G = false;
	WorldX.B = false;
	UMaterialEditingLibrary::ConnectMaterialExpressions(WorldPos, "", WorldX, "");

	UMaterialExpressionDivide SpatialPhase = Cast<UMaterialExpressionDivide>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionDivide::StaticClass(), -920, 440));
	SpatialPhase.ConstB = 180.0f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(WorldX, "", SpatialPhase, "A");

	UMaterialExpressionAdd CombinedPhase = Cast<UMaterialExpressionAdd>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionAdd::StaticClass(), -760, 320));
	UMaterialEditingLibrary::ConnectMaterialExpressions(WindTime, "", CombinedPhase, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(SpatialPhase, "", CombinedPhase, "B");

	UMaterialExpressionSine SwayWave = Cast<UMaterialExpressionSine>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSine::StaticClass(), -600, 320));
	UMaterialEditingLibrary::ConnectMaterialExpressions(CombinedPhase, "", SwayWave, "");

	UMaterialExpressionVectorParameter WindDirection = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -600, 460));
	WindDirection.ParameterName = n"WindDirectionIntensity";
	WindDirection.DefaultValue = FLinearColor(8.0f, 3.0f, 0.5f, 0.0f);
	WindDirection.Group = n"WindWPO";

	UMaterialExpressionMultiply RawOffset = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -380, 360));
	UMaterialEditingLibrary::ConnectMaterialExpressions(SwayWave, "", RawOffset, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WindDirection, "RGB", RawOffset, "B");

	UMaterialExpressionVertexColor VertexWeight = Cast<UMaterialExpressionVertexColor>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVertexColor::StaticClass(), -380, 560));

	UMaterialExpressionMultiply WeightedWpo = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -160, 420));
	UMaterialEditingLibrary::ConnectMaterialExpressions(RawOffset, "", WeightedWpo, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(VertexWeight, "R", WeightedWpo, "B");
	UMaterialEditingLibrary::ConnectMaterialProperty(WeightedWpo, "", EMaterialProperty::MP_WorldPositionOffset);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetStringField("blendMode", "BLEND_Masked");
	Report.SetStringField("shadingModel", "MSM_TwoSidedFoliage");
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Built masked foliage wind WPO material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

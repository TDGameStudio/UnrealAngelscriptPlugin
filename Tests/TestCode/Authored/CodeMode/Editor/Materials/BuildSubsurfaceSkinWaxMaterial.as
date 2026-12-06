/**
 * @version v1
 * @summary Builds a subsurface skin and wax material with thickness-modulated subsurface color, cavity specular, and scattering opacity control.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-subsurface-skin-wax-material
 */
/**
 * @begin build-subsurface-skin-wax-material
 * @summary Constructs an MSM_Subsurface UMaterial wiring BaseColor, Roughness, Cavity Specular, Normal, Thickness SubsurfaceColor, and ScatterOpacity.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/Characters";
FString AssetName = "M_Subsurface_SkinWax";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create subsurface skin/wax material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Opaque;
	Material.SetShadingModel(EMaterialShadingModel::MSM_Subsurface);

	UMaterialExpressionTextureSampleParameter2D AlbedoTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -740, -360));
	AlbedoTex.ParameterName = n"SkinAlbedoMap";
	AlbedoTex.Group = n"SkinBase";
	AlbedoTex.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialProperty(AlbedoTex, "RGB", EMaterialProperty::MP_BaseColor);

	UMaterialExpressionTextureSampleParameter2D RoughCavityTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -740, -100));
	RoughCavityTex.ParameterName = n"RoughnessCavityThicknessMap";
	RoughCavityTex.Group = n"SkinSurface";
	RoughCavityTex.SamplerType = EMaterialSamplerType::SAMPLERTYPE_LinearColor;
	RoughCavityTex.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;

	UMaterialExpressionScalarParameter SpecularScale = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -480, -160));
	SpecularScale.ParameterName = n"CavitySpecularScale";
	SpecularScale.DefaultValue = 0.48f;
	SpecularScale.Group = n"SkinSurface";

	UMaterialExpressionMultiply CavitySpecular = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -240, -160));
	UMaterialEditingLibrary::ConnectMaterialExpressions(RoughCavityTex, "G", CavitySpecular, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(SpecularScale, "", CavitySpecular, "B");
	UMaterialEditingLibrary::ConnectMaterialProperty(CavitySpecular, "", EMaterialProperty::MP_Specular);

	UMaterialExpressionClamp SafeRoughness = Cast<UMaterialExpressionClamp>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionClamp::StaticClass(), -240, -40));
	SafeRoughness.MinDefault = 0.25f;
	SafeRoughness.MaxDefault = 0.85f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(RoughCavityTex, "R", SafeRoughness, "");
	UMaterialEditingLibrary::ConnectMaterialProperty(SafeRoughness, "", EMaterialProperty::MP_Roughness);

	UMaterialExpressionTextureSampleParameter2D NormalTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -740, 180));
	NormalTex.ParameterName = n"SkinNormalMap";
	NormalTex.Group = n"SkinSurface";
	NormalTex.SamplerType = EMaterialSamplerType::SAMPLERTYPE_Normal;
	NormalTex.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialProperty(NormalTex, "RGB", EMaterialProperty::MP_Normal);

	UMaterialExpressionVectorParameter SubsurfaceTint = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -740, 420));
	SubsurfaceTint.ParameterName = n"SubsurfaceScatterColor";
	SubsurfaceTint.DefaultValue = FLinearColor(0.82f, 0.22f, 0.14f, 1.0f);
	SubsurfaceTint.Group = n"Subsurface";

	UMaterialExpressionMultiply WeightedSubsurface = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -360, 380));
	UMaterialEditingLibrary::ConnectMaterialExpressions(SubsurfaceTint, "RGB", WeightedSubsurface, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(RoughCavityTex, "B", WeightedSubsurface, "B");
	UMaterialEditingLibrary::ConnectMaterialProperty(WeightedSubsurface, "", EMaterialProperty::MP_SubsurfaceColor);

	UMaterialExpressionScalarParameter ScatterRadius = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -360, 540));
	ScatterRadius.ParameterName = n"ScatterOpacityRadius";
	ScatterRadius.DefaultValue = 0.65f;
	ScatterRadius.Group = n"Subsurface";
	UMaterialEditingLibrary::ConnectMaterialProperty(ScatterRadius, "", EMaterialProperty::MP_Opacity);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetStringField("shadingModel", "MSM_Subsurface");
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created subsurface skin/wax material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

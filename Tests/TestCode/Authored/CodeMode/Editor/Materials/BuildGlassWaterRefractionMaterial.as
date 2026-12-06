/**
 * @version v1
 * @summary Builds a translucent surface glass and water refraction material with dual-panning ripples and Fresnel-driven IOR refraction.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-glass-water-refraction-material
 */
/**
 * @begin build-glass-water-refraction-material
 * @summary Constructs a BLEND_Translucent TLM_Surface UMaterial with dual Panner normal layers and Fresnel-interpolated MP_Refraction.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/Liquids";
FString AssetName = "M_GlassWater_Refraction";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create glass/water refraction material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Translucent;
	Material.SetShadingModel(EMaterialShadingModel::MSM_DefaultLit);
	Material.TranslucencyLightingMode = ETranslucencyLightingMode::TLM_Surface;

	UMaterialExpressionVectorParameter WaterTint = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -480, -340));
	WaterTint.ParameterName = n"SurfaceTint";
	WaterTint.DefaultValue = FLinearColor(0.10f, 0.35f, 0.42f, 1.0f);
	WaterTint.Group = n"Surface";
	UMaterialEditingLibrary::ConnectMaterialProperty(WaterTint, "RGB", EMaterialProperty::MP_BaseColor);

	UMaterialExpressionScalarParameter SurfaceRoughness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -480, -160));
	SurfaceRoughness.ParameterName = n"SurfaceRoughness";
	SurfaceRoughness.DefaultValue = 0.06f;
	SurfaceRoughness.Group = n"Surface";
	UMaterialEditingLibrary::ConnectMaterialProperty(SurfaceRoughness, "", EMaterialProperty::MP_Roughness);

	UMaterialExpressionScalarParameter SurfaceSpecular = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -480, -60));
	SurfaceSpecular.ParameterName = n"SurfaceSpecular";
	SurfaceSpecular.DefaultValue = 0.65f;
	SurfaceSpecular.Group = n"Surface";
	UMaterialEditingLibrary::ConnectMaterialProperty(SurfaceSpecular, "", EMaterialProperty::MP_Specular);

	UMaterialExpressionScalarParameter BaseOpacity = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -480, 40));
	BaseOpacity.ParameterName = n"BaseOpacity";
	BaseOpacity.DefaultValue = 0.25f;
	BaseOpacity.Group = n"Surface";
	UMaterialEditingLibrary::ConnectMaterialProperty(BaseOpacity, "", EMaterialProperty::MP_Opacity);

	UMaterialExpressionPanner PannerA = Cast<UMaterialExpressionPanner>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionPanner::StaticClass(), -1020, 180));
	PannerA.SpeedX = 0.04f;
	PannerA.SpeedY = 0.02f;

	UMaterialExpressionPanner PannerB = Cast<UMaterialExpressionPanner>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionPanner::StaticClass(), -1020, 380));
	PannerB.SpeedX = -0.03f;
	PannerB.SpeedY = 0.05f;

	UMaterialExpressionTextureSampleParameter2D RippleNormalA = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -760, 160));
	RippleNormalA.ParameterName = n"RippleNormalMap";
	RippleNormalA.Group = n"Ripples";
	RippleNormalA.SamplerType = EMaterialSamplerType::SAMPLERTYPE_Normal;
	RippleNormalA.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialExpressions(PannerA, "", RippleNormalA, "UVs");

	UMaterialExpressionTextureSampleParameter2D RippleNormalB = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -760, 380));
	RippleNormalB.ParameterName = n"RippleNormalMap";
	RippleNormalB.Group = n"Ripples";
	RippleNormalB.SamplerType = EMaterialSamplerType::SAMPLERTYPE_Normal;
	RippleNormalB.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialExpressions(PannerB, "", RippleNormalB, "UVs");

	UMaterialExpressionAdd CombinedNormals = Cast<UMaterialExpressionAdd>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionAdd::StaticClass(), -480, 260));
	UMaterialEditingLibrary::ConnectMaterialExpressions(RippleNormalA, "RGB", CombinedNormals, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(RippleNormalB, "RGB", CombinedNormals, "B");

	UMaterialExpressionNormalize NormalizedRipple = Cast<UMaterialExpressionNormalize>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionNormalize::StaticClass(), -260, 260));
	UMaterialEditingLibrary::ConnectMaterialExpressions(CombinedNormals, "", NormalizedRipple, "");
	UMaterialEditingLibrary::ConnectMaterialProperty(NormalizedRipple, "", EMaterialProperty::MP_Normal);

	UMaterialExpressionFresnel FresnelNode = Cast<UMaterialExpressionFresnel>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionFresnel::StaticClass(), -620, 620));
	FresnelNode.Exponent = 4.0f;

	UMaterialExpressionScalarParameter IorAir = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -620, 740));
	IorAir.ParameterName = n"IOR_Facing";
	IorAir.DefaultValue = 1.02f;
	IorAir.Group = n"Refraction";

	UMaterialExpressionScalarParameter IorGrazing = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -620, 840));
	IorGrazing.ParameterName = n"IOR_Grazing";
	IorGrazing.DefaultValue = 1.33f;
	IorGrazing.Group = n"Refraction";

	UMaterialExpressionLinearInterpolate RefractionLerp = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -260, 680));
	UMaterialEditingLibrary::ConnectMaterialExpressions(IorAir, "", RefractionLerp, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(IorGrazing, "", RefractionLerp, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(FresnelNode, "", RefractionLerp, "Alpha");
	UMaterialEditingLibrary::ConnectMaterialProperty(RefractionLerp, "", EMaterialProperty::MP_Refraction);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetStringField("translucencyLightingMode", "TLM_Surface");
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created glass/water refraction material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

/**
 * @version v1
 * @summary Builds a DBuffer deferred decal stain material with opacity edge-softening, decal lifetime fade, roughness override, and normal blend.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-deferred-decal-stain-material
 */
/**
 * @begin build-deferred-decal-stain-material
 * @summary Constructs an MD_DeferredDecal UMaterial with DBuffer Color/Normal/Roughness output and DecalLifetimeOpacity fade control.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/Decals";
FString AssetName = "M_Decal_StainDBuffer";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create deferred decal material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.MaterialDomain = EMaterialDomain::MD_DeferredDecal;
	Material.BlendMode = EBlendMode::BLEND_Translucent;
	Material.DecalBlendMode = EDecalBlendMode::DBM_DBuffer_ColorNormalRoughness;

	UMaterialExpressionTextureSampleParameter2D StainColorTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -760, -260));
	StainColorTex.ParameterName = n"StainAlbedoAlpha";
	StainColorTex.Group = n"DecalMaps";
	StainColorTex.SamplerSource = ESamplerSourceMode::SSM_Clamp_WorldGroupSettings;

	UMaterialExpressionVectorParameter StainTint = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -760, -40));
	StainTint.ParameterName = n"StainTint";
	StainTint.DefaultValue = FLinearColor(0.28f, 0.21f, 0.16f, 1.0f);
	StainTint.Group = n"DecalMaps";

	UMaterialExpressionMultiply TintedStain = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -380, -180));
	UMaterialEditingLibrary::ConnectMaterialExpressions(StainColorTex, "RGB", TintedStain, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(StainTint, "RGB", TintedStain, "B");
	UMaterialEditingLibrary::ConnectMaterialProperty(TintedStain, "", EMaterialProperty::MP_BaseColor);

	UMaterialExpressionScalarParameter StainRoughness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -380, 40));
	StainRoughness.ParameterName = n"StainRoughness";
	StainRoughness.DefaultValue = 0.24f;
	StainRoughness.Group = n"DecalSurface";
	UMaterialEditingLibrary::ConnectMaterialProperty(StainRoughness, "", EMaterialProperty::MP_Roughness);

	UMaterialExpressionTextureSampleParameter2D StainNormalTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -760, 220));
	StainNormalTex.ParameterName = n"StainNormalMap";
	StainNormalTex.Group = n"DecalMaps";
	StainNormalTex.SamplerType = EMaterialSamplerType::SAMPLERTYPE_Normal;
	StainNormalTex.SamplerSource = ESamplerSourceMode::SSM_Clamp_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialProperty(StainNormalTex, "RGB", EMaterialProperty::MP_Normal);

	UMaterialExpressionScalarParameter EdgeHardness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -760, 460));
	EdgeHardness.ParameterName = n"EdgeHardness";
	EdgeHardness.DefaultValue = 1.25f;
	EdgeHardness.Group = n"DecalOpacity";

	UMaterialExpressionPower ShapedAlpha = Cast<UMaterialExpressionPower>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionPower::StaticClass(), -520, 420));
	UMaterialEditingLibrary::ConnectMaterialExpressions(StainColorTex, "A", ShapedAlpha, "Base");
	UMaterialEditingLibrary::ConnectMaterialExpressions(EdgeHardness, "", ShapedAlpha, "Exp");

	UMaterialExpressionDecalLifetimeOpacity LifetimeFade = Cast<UMaterialExpressionDecalLifetimeOpacity>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionDecalLifetimeOpacity::StaticClass(), -520, 560));

	UMaterialExpressionScalarParameter OpacityStrength = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -520, 660));
	OpacityStrength.ParameterName = n"OpacityStrength";
	OpacityStrength.DefaultValue = 0.85f;
	OpacityStrength.Group = n"DecalOpacity";

	UMaterialExpressionMultiply FadeScaled = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -320, 560));
	UMaterialEditingLibrary::ConnectMaterialExpressions(LifetimeFade, "", FadeScaled, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(OpacityStrength, "", FadeScaled, "B");

	UMaterialExpressionMultiply FinalAlpha = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -180, 460));
	UMaterialEditingLibrary::ConnectMaterialExpressions(ShapedAlpha, "", FinalAlpha, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(FadeScaled, "", FinalAlpha, "B");

	UMaterialExpressionSaturate ClampedAlpha = Cast<UMaterialExpressionSaturate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSaturate::StaticClass(), -40, 460));
	UMaterialEditingLibrary::ConnectMaterialExpressions(FinalAlpha, "", ClampedAlpha, "");
	UMaterialEditingLibrary::ConnectMaterialProperty(ClampedAlpha, "", EMaterialProperty::MP_Opacity);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetStringField("materialDomain", "MD_DeferredDecal");
	Report.SetStringField("decalBlendMode", "DBM_DBuffer_ColorNormalRoughness");
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created deferred decal stain material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

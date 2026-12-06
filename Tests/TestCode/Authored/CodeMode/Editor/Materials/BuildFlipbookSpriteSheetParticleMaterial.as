/**
 * @version v1
 * @summary Builds an additive unlit flipbook sprite-sheet particle VFX material with ParticleColor, ParticleSubUV, and DepthFade soft edges.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-flipbook-sprite-sheet-particle-material
 */
/**
 * @begin build-flipbook-sprite-sheet-particle-material
 * @summary Constructs a BLEND_Additive MSM_Unlit Niagara sprite UMaterial combining ParticleSubUV, ParticleColor, and DepthFade softness.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/VFX";
FString AssetName = "M_VFX_FlipbookAdditive";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create particle flipbook material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Additive;
	Material.SetShadingModel(EMaterialShadingModel::MSM_Unlit);
	Material.bUsedWithNiagaraSprites = true;

	UMaterialExpressionParticleSubUV SubUvTex = Cast<UMaterialExpressionParticleSubUV>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionParticleSubUV::StaticClass(), -740, -180));
	SubUvTex.bBlend = true;
	SubUvTex.SamplerSource = ESamplerSourceMode::SSM_Clamp_WorldGroupSettings;

	UMaterialExpressionParticleColor ParticleColor = Cast<UMaterialExpressionParticleColor>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionParticleColor::StaticClass(), -740, 120));

	UMaterialExpressionScalarParameter EmissiveScale = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -740, 320));
	EmissiveScale.ParameterName = n"EmissiveIntensity";
	EmissiveScale.DefaultValue = 3.5f;
	EmissiveScale.Group = n"VFX";

	UMaterialExpressionMultiply ColorMul = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -420, -120));
	UMaterialEditingLibrary::ConnectMaterialExpressions(SubUvTex, "RGB", ColorMul, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ParticleColor, "RGB", ColorMul, "B");

	UMaterialExpressionMultiply FinalEmissive = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -180, -80));
	UMaterialEditingLibrary::ConnectMaterialExpressions(ColorMul, "", FinalEmissive, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(EmissiveScale, "", FinalEmissive, "B");
	UMaterialEditingLibrary::ConnectMaterialProperty(FinalEmissive, "", EMaterialProperty::MP_EmissiveColor);

	UMaterialExpressionMultiply RawAlpha = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -420, 180));
	UMaterialEditingLibrary::ConnectMaterialExpressions(SubUvTex, "A", RawAlpha, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ParticleColor, "A", RawAlpha, "B");

	UMaterialExpressionScalarParameter FadeDistance = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -420, 340));
	FadeDistance.ParameterName = n"SoftParticleFadeDistance";
	FadeDistance.DefaultValue = 45.0f;
	FadeDistance.Group = n"VFX";

	UMaterialExpressionDepthFade SoftFade = Cast<UMaterialExpressionDepthFade>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionDepthFade::StaticClass(), -180, 220));
	UMaterialEditingLibrary::ConnectMaterialExpressions(RawAlpha, "", SoftFade, "InOpacity");
	UMaterialEditingLibrary::ConnectMaterialExpressions(FadeDistance, "", SoftFade, "FadeDistance");
	UMaterialEditingLibrary::ConnectMaterialProperty(SoftFade, "", EMaterialProperty::MP_Opacity);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetStringField("blendMode", "BLEND_Additive");
	Report.SetBoolField("usedWithNiagaraSprites", Material.bUsedWithNiagaraSprites);
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created flipbook particle VFX material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

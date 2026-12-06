/**
 * @version v1
 * @summary Builds a procedural sci-fi pulsing emissive panel material driven by Time, Sine modulation, and scalar/vector parameters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-scifi-pulsing-emissive-panel-material
 */
/**
 * @begin build-scifi-pulsing-emissive-panel-material
 * @summary Constructs a sci-fi panel UMaterial with a dark metallic chassis and a Sine-pulsed emissive mask circuit.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/SciFi";
FString AssetName = "M_SciFi_PulsingPanel";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create sci-fi panel material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Opaque;
	Material.SetShadingModel(EMaterialShadingModel::MSM_DefaultLit);

	UMaterialExpressionVectorParameter PanelColor = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -420, -320));
	PanelColor.ParameterName = n"PanelBaseColor";
	PanelColor.DefaultValue = FLinearColor(0.06f, 0.08f, 0.11f, 1.0f);
	PanelColor.Group = n"PanelSurface";
	UMaterialEditingLibrary::ConnectMaterialProperty(PanelColor, "RGB", EMaterialProperty::MP_BaseColor);

	UMaterialExpressionScalarParameter PanelMetallic = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -420, -140));
	PanelMetallic.ParameterName = n"PanelMetallic";
	PanelMetallic.DefaultValue = 0.85f;
	PanelMetallic.Group = n"PanelSurface";
	UMaterialEditingLibrary::ConnectMaterialProperty(PanelMetallic, "", EMaterialProperty::MP_Metallic);

	UMaterialExpressionScalarParameter PanelRoughness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -420, -40));
	PanelRoughness.ParameterName = n"PanelRoughness";
	PanelRoughness.DefaultValue = 0.32f;
	PanelRoughness.Group = n"PanelSurface";
	UMaterialEditingLibrary::ConnectMaterialProperty(PanelRoughness, "", EMaterialProperty::MP_Roughness);

	UMaterialExpressionTime TimeNode = Cast<UMaterialExpressionTime>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTime::StaticClass(), -1280, 140));
	UMaterialExpressionScalarParameter PulseSpeed = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1280, 260));
	PulseSpeed.ParameterName = n"PulseSpeed";
	PulseSpeed.DefaultValue = 1.5f;
	PulseSpeed.Group = n"EmissivePulse";

	UMaterialExpressionMultiply PhaseMul = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -1060, 180));
	UMaterialEditingLibrary::ConnectMaterialExpressions(TimeNode, "", PhaseMul, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(PulseSpeed, "", PhaseMul, "B");

	UMaterialExpressionSine SineNode = Cast<UMaterialExpressionSine>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSine::StaticClass(), -880, 180));
	SineNode.Period = 1.0f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(PhaseMul, "", SineNode, "");

	UMaterialExpressionConstantBiasScale RemapZeroOne = Cast<UMaterialExpressionConstantBiasScale>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionConstantBiasScale::StaticClass(), -700, 180));
	RemapZeroOne.Bias = 1.0f;
	RemapZeroOne.Scale = 0.5f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(SineNode, "", RemapZeroOne, "");

	UMaterialExpressionScalarParameter MinIntensity = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -700, 320));
	MinIntensity.ParameterName = n"MinEmissiveIntensity";
	MinIntensity.DefaultValue = 1.2f;
	MinIntensity.Group = n"EmissivePulse";

	UMaterialExpressionScalarParameter MaxIntensity = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -700, 420));
	MaxIntensity.ParameterName = n"MaxEmissiveIntensity";
	MaxIntensity.DefaultValue = 12.0f;
	MaxIntensity.Group = n"EmissivePulse";

	UMaterialExpressionLinearInterpolate PulseStrength = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -480, 260));
	UMaterialEditingLibrary::ConnectMaterialExpressions(MinIntensity, "", PulseStrength, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(MaxIntensity, "", PulseStrength, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(RemapZeroOne, "", PulseStrength, "Alpha");

	UMaterialExpressionVectorParameter EmissiveColor = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -480, 440));
	EmissiveColor.ParameterName = n"EmissiveColor";
	EmissiveColor.DefaultValue = FLinearColor(0.05f, 0.72f, 1.0f, 1.0f);
	EmissiveColor.Group = n"EmissivePulse";

	UMaterialExpressionTextureSampleParameter2D EmissiveMask = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -480, 620));
	EmissiveMask.ParameterName = n"EmissiveMaskMap";
	EmissiveMask.Group = n"EmissivePulse";
	EmissiveMask.SamplerType = EMaterialSamplerType::SAMPLERTYPE_LinearGrayscale;

	UMaterialExpressionMultiply ColorScaled = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -260, 340));
	UMaterialEditingLibrary::ConnectMaterialExpressions(EmissiveColor, "RGB", ColorScaled, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(PulseStrength, "", ColorScaled, "B");

	UMaterialExpressionMultiply MaskedEmissive = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -100, 420));
	UMaterialEditingLibrary::ConnectMaterialExpressions(ColorScaled, "", MaskedEmissive, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(EmissiveMask, "R", MaskedEmissive, "B");
	UMaterialEditingLibrary::ConnectMaterialProperty(MaskedEmissive, "", EMaterialProperty::MP_EmissiveColor);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetNumberField("expressionCount", NodeCount);
	Report.SetNumberField("pulseSpeedDefault", 1.5);

	Log(f"Created sci-fi pulsing emissive material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

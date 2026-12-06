/**
 * @version v1
 * @summary Builds a translucent unlit Fresnel rim-light hologram material with animated world-space scanlines.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-fresnel-rim-hologram-material
 */
/**
 * @begin build-fresnel-rim-hologram-material
 * @summary Constructs a BLEND_Translucent MSM_Unlit hologram UMaterial combining Fresnel rim falloff and scrolling Z-axis scanlines.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/VFX";
FString AssetName = "M_Hologram_FresnelRim";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create hologram material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Translucent;
	Material.SetShadingModel(EMaterialShadingModel::MSM_Unlit);
	Material.TwoSided = true;

	UMaterialExpressionScalarParameter FresnelExp = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -920, -260));
	FresnelExp.ParameterName = n"FresnelExponent";
	FresnelExp.DefaultValue = 3.5f;
	FresnelExp.Group = n"HologramRim";

	UMaterialExpressionScalarParameter BaseReflect = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -920, -160));
	BaseReflect.ParameterName = n"BaseReflectFraction";
	BaseReflect.DefaultValue = 0.08f;
	BaseReflect.Group = n"HologramRim";

	UMaterialExpressionFresnel FresnelNode = Cast<UMaterialExpressionFresnel>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionFresnel::StaticClass(), -660, -220));
	UMaterialEditingLibrary::ConnectMaterialExpressions(FresnelExp, "", FresnelNode, "ExponentIn");
	UMaterialEditingLibrary::ConnectMaterialExpressions(BaseReflect, "", FresnelNode, "BaseReflectFractionIn");

	UMaterialExpressionWorldPosition WorldPos = Cast<UMaterialExpressionWorldPosition>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionWorldPosition::StaticClass(), -1280, 140));
	UMaterialExpressionComponentMask PosZ = Cast<UMaterialExpressionComponentMask>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionComponentMask::StaticClass(), -1060, 140));
	PosZ.R = false;
	PosZ.G = false;
	PosZ.B = true;
	UMaterialEditingLibrary::ConnectMaterialExpressions(WorldPos, "", PosZ, "");

	UMaterialExpressionScalarParameter ScanlineDensity = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1060, 260));
	ScanlineDensity.ParameterName = n"ScanlineDensity";
	ScanlineDensity.DefaultValue = 0.25f;
	ScanlineDensity.Group = n"Scanlines";

	UMaterialExpressionMultiply ScaledZ = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -860, 180));
	UMaterialEditingLibrary::ConnectMaterialExpressions(PosZ, "", ScaledZ, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScanlineDensity, "", ScaledZ, "B");

	UMaterialExpressionTime TimeNode = Cast<UMaterialExpressionTime>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTime::StaticClass(), -1060, 380));
	UMaterialExpressionScalarParameter ScrollSpeed = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1060, 480));
	ScrollSpeed.ParameterName = n"ScanlineScrollSpeed";
	ScrollSpeed.DefaultValue = 1.8f;
	ScrollSpeed.Group = n"Scanlines";

	UMaterialExpressionMultiply TimeOffset = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -860, 400));
	UMaterialEditingLibrary::ConnectMaterialExpressions(TimeNode, "", TimeOffset, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScrollSpeed, "", TimeOffset, "B");

	UMaterialExpressionAdd ScanPhase = Cast<UMaterialExpressionAdd>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionAdd::StaticClass(), -680, 240));
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScaledZ, "", ScanPhase, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(TimeOffset, "", ScanPhase, "B");

	UMaterialExpressionSine ScanWave = Cast<UMaterialExpressionSine>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSine::StaticClass(), -520, 240));
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScanPhase, "", ScanWave, "");

	UMaterialExpressionConstantBiasScale ScanMask = Cast<UMaterialExpressionConstantBiasScale>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionConstantBiasScale::StaticClass(), -360, 240));
	ScanMask.Bias = 1.5f;
	ScanMask.Scale = 0.4f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScanWave, "", ScanMask, "");

	UMaterialExpressionMultiply CombinedAlpha = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -200, 40));
	UMaterialEditingLibrary::ConnectMaterialExpressions(FresnelNode, "", CombinedAlpha, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScanMask, "", CombinedAlpha, "B");

	UMaterialExpressionSaturate ClampedOpacity = Cast<UMaterialExpressionSaturate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSaturate::StaticClass(), -60, 120));
	UMaterialEditingLibrary::ConnectMaterialExpressions(CombinedAlpha, "", ClampedOpacity, "");
	UMaterialEditingLibrary::ConnectMaterialProperty(ClampedOpacity, "", EMaterialProperty::MP_Opacity);

	UMaterialExpressionVectorParameter HoloColor = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -480, -40));
	HoloColor.ParameterName = n"HologramColor";
	HoloColor.DefaultValue = FLinearColor(0.08f, 0.92f, 1.0f, 1.0f);
	HoloColor.Group = n"HologramRim";

	UMaterialExpressionScalarParameter EmissiveBoost = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -480, -140));
	EmissiveBoost.ParameterName = n"EmissiveBoost";
	EmissiveBoost.DefaultValue = 6.0f;
	EmissiveBoost.Group = n"HologramRim";

	UMaterialExpressionMultiply BoostedColor = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -220, -120));
	UMaterialEditingLibrary::ConnectMaterialExpressions(HoloColor, "RGB", BoostedColor, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(EmissiveBoost, "", BoostedColor, "B");

	UMaterialExpressionMultiply FinalEmissive = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -60, -80));
	UMaterialEditingLibrary::ConnectMaterialExpressions(BoostedColor, "", FinalEmissive, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(CombinedAlpha, "", FinalEmissive, "B");
	UMaterialEditingLibrary::ConnectMaterialProperty(FinalEmissive, "", EMaterialProperty::MP_EmissiveColor);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetStringField("blendMode", "BLEND_Translucent");
	Report.SetStringField("shadingModel", "MSM_Unlit");
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created Fresnel rim hologram material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

/**
 * @version v1
 * @summary Builds a layered master material template using MakeMaterialAttributes, BlendMaterialAttributes, and BreakMaterialAttributes into MP_MaterialAttributes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-material-attributes-layered-master-template
 */
/**
 * @begin build-material-attributes-layered-master-template
 * @summary Constructs a bUseMaterialAttributes UMaterial blending Base and Overlay MakeMaterialAttributes structs with a mask parameter.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/Master";
FString AssetName = "M_Master_LayeredAttributes";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create layered attributes master material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.bUseMaterialAttributes = true;
	Material.BlendMode = EBlendMode::BLEND_Opaque;
	Material.SetShadingModel(EMaterialShadingModel::MSM_DefaultLit);

	UMaterialExpressionVectorParameter BaseAlbedo = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -1080, -360));
	BaseAlbedo.ParameterName = n"Base_Albedo";
	BaseAlbedo.DefaultValue = FLinearColor(0.24f, 0.24f, 0.26f, 1.0f);
	BaseAlbedo.Group = n"Layer_Base";

	UMaterialExpressionScalarParameter BaseRough = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1080, -180));
	BaseRough.ParameterName = n"Base_Roughness";
	BaseRough.DefaultValue = 0.60f;
	BaseRough.Group = n"Layer_Base";

	UMaterialExpressionScalarParameter BaseMetal = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1080, -80));
	BaseMetal.ParameterName = n"Base_Metallic";
	BaseMetal.DefaultValue = 0.0f;
	BaseMetal.Group = n"Layer_Base";

	UMaterialExpressionMakeMaterialAttributes BaseAttrs = Cast<UMaterialExpressionMakeMaterialAttributes>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMakeMaterialAttributes::StaticClass(), -740, -280));
	UMaterialEditingLibrary::ConnectMaterialExpressions(BaseAlbedo, "RGB", BaseAttrs, "BaseColor");
	UMaterialEditingLibrary::ConnectMaterialExpressions(BaseRough, "", BaseAttrs, "Roughness");
	UMaterialEditingLibrary::ConnectMaterialExpressions(BaseMetal, "", BaseAttrs, "Metallic");

	UMaterialExpressionVectorParameter OverlayAlbedo = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -1080, 140));
	OverlayAlbedo.ParameterName = n"Overlay_Albedo";
	OverlayAlbedo.DefaultValue = FLinearColor(0.75f, 0.56f, 0.22f, 1.0f);
	OverlayAlbedo.Group = n"Layer_Overlay";

	UMaterialExpressionScalarParameter OverlayRough = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1080, 320));
	OverlayRough.ParameterName = n"Overlay_Roughness";
	OverlayRough.DefaultValue = 0.25f;
	OverlayRough.Group = n"Layer_Overlay";

	UMaterialExpressionScalarParameter OverlayMetal = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1080, 420));
	OverlayMetal.ParameterName = n"Overlay_Metallic";
	OverlayMetal.DefaultValue = 0.90f;
	OverlayMetal.Group = n"Layer_Overlay";

	UMaterialExpressionMakeMaterialAttributes OverlayAttrs = Cast<UMaterialExpressionMakeMaterialAttributes>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMakeMaterialAttributes::StaticClass(), -740, 220));
	UMaterialEditingLibrary::ConnectMaterialExpressions(OverlayAlbedo, "RGB", OverlayAttrs, "BaseColor");
	UMaterialEditingLibrary::ConnectMaterialExpressions(OverlayRough, "", OverlayAttrs, "Roughness");
	UMaterialEditingLibrary::ConnectMaterialExpressions(OverlayMetal, "", OverlayAttrs, "Metallic");

	UMaterialExpressionTextureSampleParameter2D BlendMaskTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -740, 520));
	BlendMaskTex.ParameterName = n"OverlayBlendMask";
	BlendMaskTex.Group = n"Layer_Mask";
	BlendMaskTex.SamplerType = EMaterialSamplerType::SAMPLERTYPE_LinearGrayscale;

	UMaterialExpressionBlendMaterialAttributes BlendedAttrs = Cast<UMaterialExpressionBlendMaterialAttributes>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionBlendMaterialAttributes::StaticClass(), -420, 40));
	UMaterialEditingLibrary::ConnectMaterialExpressions(BaseAttrs, "", BlendedAttrs, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(OverlayAttrs, "", BlendedAttrs, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(BlendMaskTex, "R", BlendedAttrs, "Alpha");

	UMaterialExpressionBreakMaterialAttributes BreakTap = Cast<UMaterialExpressionBreakMaterialAttributes>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionBreakMaterialAttributes::StaticClass(), -220, 240));
	UMaterialEditingLibrary::ConnectMaterialExpressions(BlendedAttrs, "", BreakTap, "");

	UMaterialExpressionClamp SafeRoughness = Cast<UMaterialExpressionClamp>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionClamp::StaticClass(), -20, 280));
	SafeRoughness.MinDefault = 0.04f;
	SafeRoughness.MaxDefault = 0.98f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(BreakTap, "Roughness", SafeRoughness, "");

	UMaterialExpressionSetMaterialAttributes FinalAttrs = Cast<UMaterialExpressionSetMaterialAttributes>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSetMaterialAttributes::StaticClass(), 160, 40));
	UMaterialEditingLibrary::ConnectMaterialExpressions(BlendedAttrs, "", FinalAttrs, "");
	UMaterialEditingLibrary::ConnectMaterialProperty(FinalAttrs, "", EMaterialProperty::MP_MaterialAttributes);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetBoolField("useMaterialAttributes", Material.bUseMaterialAttributes);
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created MaterialAttributes layered master template {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

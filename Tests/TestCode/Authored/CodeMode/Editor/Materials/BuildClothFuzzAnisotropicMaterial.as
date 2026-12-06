/**
 * @version v1
 * @summary Builds an MSM_Cloth fabric material with micro-weave tiled detail normal, fuzz tint, and cloth intensity mask.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-cloth-fuzz-anisotropic-material
 */
/**
 * @begin build-cloth-fuzz-anisotropic-material
 * @summary Constructs a cloth UMaterial using MSM_Cloth with BaseColor, Roughness, FuzzColor (MP_SubsurfaceColor), ClothMask (MP_Opacity), and micro-weave normal.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/Characters";
FString AssetName = "M_Cloth_MicroWeaveFuzz";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create cloth fuzz material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Opaque;
	Material.SetShadingModel(EMaterialShadingModel::MSM_Cloth);
	Material.TwoSided = true;

	UMaterialExpressionTextureSampleParameter2D FabricAlbedo = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -740, -340));
	FabricAlbedo.ParameterName = n"FabricBaseColor";
	FabricAlbedo.Group = n"ClothBase";
	FabricAlbedo.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialProperty(FabricAlbedo, "RGB", EMaterialProperty::MP_BaseColor);

	UMaterialExpressionScalarParameter FabricRoughness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -480, -140));
	FabricRoughness.ParameterName = n"FabricRoughness";
	FabricRoughness.DefaultValue = 0.86f;
	FabricRoughness.Group = n"ClothBase";
	UMaterialEditingLibrary::ConnectMaterialProperty(FabricRoughness, "", EMaterialProperty::MP_Roughness);

	UMaterialExpressionVectorParameter FuzzColor = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -480, -20));
	FuzzColor.ParameterName = n"FuzzTint";
	FuzzColor.DefaultValue = FLinearColor(0.62f, 0.58f, 0.55f, 1.0f);
	FuzzColor.Group = n"ClothFuzz";
	UMaterialEditingLibrary::ConnectMaterialProperty(FuzzColor, "RGB", EMaterialProperty::MP_SubsurfaceColor);

	UMaterialExpressionScalarParameter ClothStrength = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -480, 140));
	ClothStrength.ParameterName = n"ClothFuzzStrength";
	ClothStrength.DefaultValue = 0.75f;
	ClothStrength.Group = n"ClothFuzz";
	UMaterialEditingLibrary::ConnectMaterialProperty(ClothStrength, "", EMaterialProperty::MP_Opacity);

	UMaterialExpressionTextureCoordinate DetailUv = Cast<UMaterialExpressionTextureCoordinate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureCoordinate::StaticClass(), -1160, 320));
	UMaterialExpressionScalarParameter WeaveTiling = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1160, 440));
	WeaveTiling.ParameterName = n"MicroWeaveTiling";
	WeaveTiling.DefaultValue = 16.0f;
	WeaveTiling.Group = n"ClothNormal";

	UMaterialExpressionMultiply TiledUv = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -940, 360));
	UMaterialEditingLibrary::ConnectMaterialExpressions(DetailUv, "", TiledUv, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WeaveTiling, "", TiledUv, "B");

	UMaterialExpressionTextureSampleParameter2D BaseNormal = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -740, 220));
	BaseNormal.ParameterName = n"FabricBaseNormal";
	BaseNormal.Group = n"ClothNormal";
	BaseNormal.SamplerType = EMaterialSamplerType::SAMPLERTYPE_Normal;
	BaseNormal.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;

	UMaterialExpressionTextureSampleParameter2D WeaveNormal = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -740, 440));
	WeaveNormal.ParameterName = n"MicroWeaveNormal";
	WeaveNormal.Group = n"ClothNormal";
	WeaveNormal.SamplerType = EMaterialSamplerType::SAMPLERTYPE_Normal;
	WeaveNormal.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialExpressions(TiledUv, "", WeaveNormal, "UVs");

	UMaterialExpressionAdd CombinedNormal = Cast<UMaterialExpressionAdd>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionAdd::StaticClass(), -420, 340));
	UMaterialEditingLibrary::ConnectMaterialExpressions(BaseNormal, "RGB", CombinedNormal, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WeaveNormal, "RGB", CombinedNormal, "B");

	UMaterialExpressionNormalize NormalizedOut = Cast<UMaterialExpressionNormalize>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionNormalize::StaticClass(), -200, 340));
	UMaterialEditingLibrary::ConnectMaterialExpressions(CombinedNormal, "", NormalizedOut, "");
	UMaterialEditingLibrary::ConnectMaterialProperty(NormalizedOut, "", EMaterialProperty::MP_Normal);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetStringField("shadingModel", "MSM_Cloth");
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created cloth fuzz material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

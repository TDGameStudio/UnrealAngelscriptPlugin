/**
 * @version v1
 * @summary Builds a terrain material writing BaseColor, Roughness, Specular, Normal, and WorldHeight to a RuntimeVirtualTextureOutput expression.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-runtime-virtual-texture-output-material
 */
/**
 * @begin build-runtime-virtual-texture-output-material
 * @summary Constructs a landscape UMaterial wired to both standard PBR outputs and a UMaterialExpressionRuntimeVirtualTextureOutput node.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/Landscape";
FString AssetName = "M_Landscape_RvtOutput";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create RVT output material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Opaque;
	Material.SetShadingModel(EMaterialShadingModel::MSM_DefaultLit);

	UMaterialExpressionTextureSampleParameter2D GroundAlbedo = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -780, -320));
	GroundAlbedo.ParameterName = n"GroundAlbedo";
	GroundAlbedo.Group = n"GroundLayer";
	GroundAlbedo.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;

	UMaterialExpressionScalarParameter GroundRoughness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -780, -80));
	GroundRoughness.ParameterName = n"GroundRoughness";
	GroundRoughness.DefaultValue = 0.82f;
	GroundRoughness.Group = n"GroundLayer";

	UMaterialExpressionScalarParameter GroundSpecular = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -780, 20));
	GroundSpecular.ParameterName = n"GroundSpecular";
	GroundSpecular.DefaultValue = 0.35f;
	GroundSpecular.Group = n"GroundLayer";

	UMaterialExpressionTextureSampleParameter2D GroundNormal = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -780, 140));
	GroundNormal.ParameterName = n"GroundNormal";
	GroundNormal.Group = n"GroundLayer";
	GroundNormal.SamplerType = EMaterialSamplerType::SAMPLERTYPE_Normal;
	GroundNormal.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;

	UMaterialExpressionWorldPosition WorldPos = Cast<UMaterialExpressionWorldPosition>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionWorldPosition::StaticClass(), -780, 400));
	UMaterialExpressionComponentMask WorldHeightZ = Cast<UMaterialExpressionComponentMask>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionComponentMask::StaticClass(), -540, 400));
	WorldHeightZ.R = false;
	WorldHeightZ.G = false;
	WorldHeightZ.B = true;
	UMaterialEditingLibrary::ConnectMaterialExpressions(WorldPos, "", WorldHeightZ, "");

	UMaterialExpressionConstant FullMask = Cast<UMaterialExpressionConstant>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionConstant::StaticClass(), -540, 520));
	FullMask.R = 1.0f;

	UMaterialEditingLibrary::ConnectMaterialProperty(GroundAlbedo, "RGB", EMaterialProperty::MP_BaseColor);
	UMaterialEditingLibrary::ConnectMaterialProperty(GroundSpecular, "", EMaterialProperty::MP_Specular);
	UMaterialEditingLibrary::ConnectMaterialProperty(GroundRoughness, "", EMaterialProperty::MP_Roughness);
	UMaterialEditingLibrary::ConnectMaterialProperty(GroundNormal, "RGB", EMaterialProperty::MP_Normal);

	UMaterialExpressionRuntimeVirtualTextureOutput RvtOutput = Cast<UMaterialExpressionRuntimeVirtualTextureOutput>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionRuntimeVirtualTextureOutput::StaticClass(), -140, 240));
	UMaterialEditingLibrary::ConnectMaterialExpressions(GroundAlbedo, "RGB", RvtOutput, "BaseColor");
	UMaterialEditingLibrary::ConnectMaterialExpressions(GroundSpecular, "", RvtOutput, "Specular");
	UMaterialEditingLibrary::ConnectMaterialExpressions(GroundRoughness, "", RvtOutput, "Roughness");
	UMaterialEditingLibrary::ConnectMaterialExpressions(GroundNormal, "RGB", RvtOutput, "Normal");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WorldHeightZ, "", RvtOutput, "WorldHeight");
	UMaterialEditingLibrary::ConnectMaterialExpressions(FullMask, "", RvtOutput, "Mask");

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetBoolField("hasRvtOutput", RvtOutput != nullptr);
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created Runtime Virtual Texture output material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

/**
 * @version v1
 * @summary Builds a Parallax Occlusion Mapping brick material invoking the engine ParallaxOcclusionMapping function and driving PixelDepthOffset.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-parallax-occlusion-mapping-brick-material
 */
/**
 * @begin build-parallax-occlusion-mapping-brick-material
 * @summary Constructs a POM UMaterial binding TextureObjectParameter heightmap, step budgets, offset UVs, and MP_PixelDepthOffset.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/Architecture";
FString AssetName = "M_Brick_ParallaxOcclusion";
UMaterialFunction PomFunction = Cast<UMaterialFunction>(
	UEditorAssetSubsystem::Get().LoadAsset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/ParallaxOcclusionMapping"));
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create POM brick material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Opaque;
	Material.SetShadingModel(EMaterialShadingModel::MSM_DefaultLit);

	UMaterialExpressionTextureObjectParameter HeightMapObj = Cast<UMaterialExpressionTextureObjectParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureObjectParameter::StaticClass(), -1160, -140));
	HeightMapObj.ParameterName = n"HeightMapObject";
	HeightMapObj.Group = n"Parallax";

	UMaterialExpressionScalarParameter HeightRatio = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1160, 60));
	HeightRatio.ParameterName = n"HeightRatio";
	HeightRatio.DefaultValue = 0.04f;
	HeightRatio.Group = n"Parallax";

	UMaterialExpressionScalarParameter MinSteps = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1160, 160));
	MinSteps.ParameterName = n"MinSteps";
	MinSteps.DefaultValue = 8.0f;
	MinSteps.Group = n"Parallax";

	UMaterialExpressionScalarParameter MaxSteps = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1160, 260));
	MaxSteps.ParameterName = n"MaxSteps";
	MaxSteps.DefaultValue = 32.0f;
	MaxSteps.Group = n"Parallax";

	UMaterialExpressionTextureCoordinate BaseUv = Cast<UMaterialExpressionTextureCoordinate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureCoordinate::StaticClass(), -1160, 380));

	UMaterialExpressionMaterialFunctionCall PomCall = Cast<UMaterialExpressionMaterialFunctionCall>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMaterialFunctionCall::StaticClass(), -820, 40));
	bool bPomBound = false;
	if (PomFunction != nullptr)
	{
		PomCall.SetMaterialFunction(PomFunction);
		UMaterialEditingLibrary::ConnectMaterialExpressions(HeightMapObj, "", PomCall, "Heightmap Texture (T2d)");
		UMaterialEditingLibrary::ConnectMaterialExpressions(HeightRatio, "", PomCall, "Height Ratio (S)");
		UMaterialEditingLibrary::ConnectMaterialExpressions(MinSteps, "", PomCall, "Min Steps (S)");
		UMaterialEditingLibrary::ConnectMaterialExpressions(MaxSteps, "", PomCall, "Max Steps (S)");
		UMaterialEditingLibrary::ConnectMaterialExpressions(BaseUv, "", PomCall, "UVs (V2)");
		bPomBound = true;
	}

	UMaterialExpressionTextureSampleParameter2D BrickAlbedo = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -440, -240));
	BrickAlbedo.ParameterName = n"BrickAlbedo";
	BrickAlbedo.Group = n"BrickMaps";
	BrickAlbedo.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;

	UMaterialExpressionTextureSampleParameter2D BrickNormal = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -440, 20));
	BrickNormal.ParameterName = n"BrickNormal";
	BrickNormal.Group = n"BrickMaps";
	BrickNormal.SamplerType = EMaterialSamplerType::SAMPLERTYPE_Normal;
	BrickNormal.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;

	UMaterialExpressionTextureSampleParameter2D BrickRough = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -440, 280));
	BrickRough.ParameterName = n"BrickRoughness";
	BrickRough.Group = n"BrickMaps";
	BrickRough.SamplerType = EMaterialSamplerType::SAMPLERTYPE_LinearGrayscale;
	BrickRough.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;

	if (bPomBound)
	{
		UMaterialEditingLibrary::ConnectMaterialExpressions(PomCall, "Parallax UVs", BrickAlbedo, "UVs");
		UMaterialEditingLibrary::ConnectMaterialExpressions(PomCall, "Parallax UVs", BrickNormal, "UVs");
		UMaterialEditingLibrary::ConnectMaterialExpressions(PomCall, "Parallax UVs", BrickRough, "UVs");
		UMaterialEditingLibrary::ConnectMaterialProperty(PomCall, "Pixel Depth Offset", EMaterialProperty::MP_PixelDepthOffset);
	}

	UMaterialEditingLibrary::ConnectMaterialProperty(BrickAlbedo, "RGB", EMaterialProperty::MP_BaseColor);
	UMaterialEditingLibrary::ConnectMaterialProperty(BrickNormal, "RGB", EMaterialProperty::MP_Normal);
	UMaterialEditingLibrary::ConnectMaterialProperty(BrickRough, "R", EMaterialProperty::MP_Roughness);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetBoolField("pomFunctionBound", bPomBound);
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created Parallax Occlusion Mapping brick material {Material.GetPathName()} (POM bound: {bPomBound}).");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

/**
 * @version v1
 * @summary Builds a three-layer vertex-color blend material blending Base, LayerA, and LayerB albedo and roughness maps via R and G vertex channels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-vertex-color-three-layer-blend-material
 */
/**
 * @begin build-vertex-color-three-layer-blend-material
 * @summary Constructs a vertex-painted 3-layer surface blend UMaterial with contrast-boosted R/G mask blending for BaseColor and Roughness.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/Environment";
FString AssetName = "M_VertexBlend_ThreeLayer";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create vertex blend material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Opaque;
	Material.SetShadingModel(EMaterialShadingModel::MSM_DefaultLit);

	UMaterialExpressionVertexColor VertexColor = Cast<UMaterialExpressionVertexColor>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVertexColor::StaticClass(), -1040, 260));
	UMaterialExpressionScalarParameter BlendContrast = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1040, 440));
	BlendContrast.ParameterName = n"BlendContrast";
	BlendContrast.DefaultValue = 1.4f;
	BlendContrast.Group = n"BlendMasks";

	UMaterialExpressionPower MaskAPow = Cast<UMaterialExpressionPower>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionPower::StaticClass(), -800, 220));
	UMaterialEditingLibrary::ConnectMaterialExpressions(VertexColor, "R", MaskAPow, "Base");
	UMaterialEditingLibrary::ConnectMaterialExpressions(BlendContrast, "", MaskAPow, "Exp");

	UMaterialExpressionSaturate MaskA = Cast<UMaterialExpressionSaturate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSaturate::StaticClass(), -620, 220));
	UMaterialEditingLibrary::ConnectMaterialExpressions(MaskAPow, "", MaskA, "");

	UMaterialExpressionPower MaskBPow = Cast<UMaterialExpressionPower>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionPower::StaticClass(), -800, 360));
	UMaterialEditingLibrary::ConnectMaterialExpressions(VertexColor, "G", MaskBPow, "Base");
	UMaterialEditingLibrary::ConnectMaterialExpressions(BlendContrast, "", MaskBPow, "Exp");

	UMaterialExpressionSaturate MaskB = Cast<UMaterialExpressionSaturate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSaturate::StaticClass(), -620, 360));
	UMaterialEditingLibrary::ConnectMaterialExpressions(MaskBPow, "", MaskB, "");

	UMaterialExpressionTextureSampleParameter2D BaseTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -960, -420));
	BaseTex.ParameterName = n"Layer0_BaseColor";
	BaseTex.Group = n"Layer0_Base";
	BaseTex.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;

	UMaterialExpressionTextureSampleParameter2D LayerATex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -960, -200));
	LayerATex.ParameterName = n"Layer1_Red_BaseColor";
	LayerATex.Group = n"Layer1_Red";
	LayerATex.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;

	UMaterialExpressionTextureSampleParameter2D LayerBTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -960, 20));
	LayerBTex.ParameterName = n"Layer2_Green_BaseColor";
	LayerBTex.Group = n"Layer2_Green";
	LayerBTex.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;

	UMaterialExpressionLinearInterpolate ColorLerpA = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -420, -280));
	UMaterialEditingLibrary::ConnectMaterialExpressions(BaseTex, "RGB", ColorLerpA, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(LayerATex, "RGB", ColorLerpA, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(MaskA, "", ColorLerpA, "Alpha");

	UMaterialExpressionLinearInterpolate ColorLerpB = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -180, -200));
	UMaterialEditingLibrary::ConnectMaterialExpressions(ColorLerpA, "", ColorLerpB, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(LayerBTex, "RGB", ColorLerpB, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(MaskB, "", ColorLerpB, "Alpha");
	UMaterialEditingLibrary::ConnectMaterialProperty(ColorLerpB, "", EMaterialProperty::MP_BaseColor);

	UMaterialExpressionScalarParameter Rough0 = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -620, 520));
	Rough0.ParameterName = n"Layer0_Roughness";
	Rough0.DefaultValue = 0.72f;
	Rough0.Group = n"Layer0_Base";

	UMaterialExpressionScalarParameter Rough1 = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -620, 620));
	Rough1.ParameterName = n"Layer1_Roughness";
	Rough1.DefaultValue = 0.45f;
	Rough1.Group = n"Layer1_Red";

	UMaterialExpressionScalarParameter Rough2 = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -620, 720));
	Rough2.ParameterName = n"Layer2_Roughness";
	Rough2.DefaultValue = 0.88f;
	Rough2.Group = n"Layer2_Green";

	UMaterialExpressionLinearInterpolate RoughLerpA = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -360, 560));
	UMaterialEditingLibrary::ConnectMaterialExpressions(Rough0, "", RoughLerpA, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(Rough1, "", RoughLerpA, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(MaskA, "", RoughLerpA, "Alpha");

	UMaterialExpressionLinearInterpolate RoughLerpB = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -160, 620));
	UMaterialEditingLibrary::ConnectMaterialExpressions(RoughLerpA, "", RoughLerpB, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(Rough2, "", RoughLerpB, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(MaskB, "", RoughLerpB, "Alpha");
	UMaterialEditingLibrary::ConnectMaterialProperty(RoughLerpB, "", EMaterialProperty::MP_Roughness);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetNumberField("layerCount", 3);
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created 3-layer vertex color blend material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

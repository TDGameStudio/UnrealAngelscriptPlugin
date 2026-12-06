/**
 * @version v1
 * @summary Builds a post-process Sobel edge-outline material sampling PostProcessInput0 and CustomDepth at offset texel coordinates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-post-process-outline-sobel-material
 */
/**
 * @begin build-post-process-outline-sobel-material
 * @summary Constructs an MD_PostProcess UMaterial comparing CustomDepth neighbor samples with SceneTexelSize to composite outline strokes.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/PostProcess";
FString AssetName = "M_PP_OutlineEdgeDetect";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create post-process outline material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.MaterialDomain = EMaterialDomain::MD_PostProcess;
	Material.BlendableLocation = EBlendableLocation::BL_BeforeTranslucency;

	UMaterialExpressionSceneTexture SceneColor = Cast<UMaterialExpressionSceneTexture>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSceneTexture::StaticClass(), -760, -320));
	SceneColor.SceneTextureId = ESceneTextureId::PPI_PostProcessInput0;

	UMaterialExpressionScreenPosition ScreenPos = Cast<UMaterialExpressionScreenPosition>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScreenPosition::StaticClass(), -1340, 80));
	UMaterialExpressionSceneTexelSize TexelSize = Cast<UMaterialExpressionSceneTexelSize>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSceneTexelSize::StaticClass(), -1340, 220));
	UMaterialExpressionScalarParameter OutlineWidth = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1340, 340));
	OutlineWidth.ParameterName = n"OutlineThicknessPx";
	OutlineWidth.DefaultValue = 2.0f;
	OutlineWidth.Group = n"Outline";

	UMaterialExpressionMultiply TexelStep = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -1120, 260));
	UMaterialEditingLibrary::ConnectMaterialExpressions(TexelSize, "", TexelStep, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(OutlineWidth, "", TexelStep, "B");

	UMaterialExpressionAdd OffsetUvPlus = Cast<UMaterialExpressionAdd>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionAdd::StaticClass(), -920, 60));
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScreenPos, "", OffsetUvPlus, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(TexelStep, "", OffsetUvPlus, "B");

	UMaterialExpressionSubtract OffsetUvMinus = Cast<UMaterialExpressionSubtract>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSubtract::StaticClass(), -920, 240));
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScreenPos, "", OffsetUvMinus, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(TexelStep, "", OffsetUvMinus, "B");

	UMaterialExpressionSceneTexture DepthPlus = Cast<UMaterialExpressionSceneTexture>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSceneTexture::StaticClass(), -680, 60));
	DepthPlus.SceneTextureId = ESceneTextureId::PPI_CustomDepth;
	UMaterialEditingLibrary::ConnectMaterialExpressions(OffsetUvPlus, "", DepthPlus, "UVs");

	UMaterialExpressionSceneTexture DepthMinus = Cast<UMaterialExpressionSceneTexture>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSceneTexture::StaticClass(), -680, 260));
	DepthMinus.SceneTextureId = ESceneTextureId::PPI_CustomDepth;
	UMaterialEditingLibrary::ConnectMaterialExpressions(OffsetUvMinus, "", DepthMinus, "UVs");

	UMaterialExpressionSubtract DepthDiff = Cast<UMaterialExpressionSubtract>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSubtract::StaticClass(), -440, 140));
	UMaterialEditingLibrary::ConnectMaterialExpressions(DepthPlus, "Color", DepthDiff, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(DepthMinus, "Color", DepthDiff, "B");

	UMaterialExpressionAbs EdgeMagnitude = Cast<UMaterialExpressionAbs>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionAbs::StaticClass(), -280, 140));
	UMaterialEditingLibrary::ConnectMaterialExpressions(DepthDiff, "", EdgeMagnitude, "");

	UMaterialExpressionScalarParameter DepthThreshold = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -440, 320));
	DepthThreshold.ParameterName = n"DepthEdgeThreshold";
	DepthThreshold.DefaultValue = 15.0f;
	DepthThreshold.Group = n"Outline";

	UMaterialExpressionDivide NormalizedEdge = Cast<UMaterialExpressionDivide>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionDivide::StaticClass(), -140, 180));
	UMaterialEditingLibrary::ConnectMaterialExpressions(EdgeMagnitude, "", NormalizedEdge, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(DepthThreshold, "", NormalizedEdge, "B");

	UMaterialExpressionSaturate EdgeMask = Cast<UMaterialExpressionSaturate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSaturate::StaticClass(), 0, 180));
	UMaterialEditingLibrary::ConnectMaterialExpressions(NormalizedEdge, "", EdgeMask, "");

	UMaterialExpressionVectorParameter OutlineColor = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -440, -140));
	OutlineColor.ParameterName = n"OutlineColor";
	OutlineColor.DefaultValue = FLinearColor(1.0f, 0.52f, 0.04f, 1.0f);
	OutlineColor.Group = n"Outline";

	UMaterialExpressionLinearInterpolate CompositeOut = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), 160, -120));
	UMaterialEditingLibrary::ConnectMaterialExpressions(SceneColor, "Color", CompositeOut, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(OutlineColor, "RGB", CompositeOut, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(EdgeMask, "", CompositeOut, "Alpha");
	UMaterialEditingLibrary::ConnectMaterialProperty(CompositeOut, "", EMaterialProperty::MP_EmissiveColor);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetStringField("materialDomain", "MD_PostProcess");
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created post-process Sobel outline material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

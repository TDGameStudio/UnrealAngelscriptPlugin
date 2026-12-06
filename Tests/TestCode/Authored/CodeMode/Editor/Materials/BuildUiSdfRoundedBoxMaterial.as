/**
 * @version v1
 * @summary Builds a procedural UI SDF rounded-box material with configurable corner radius, anti-aliased edge softness, fill color, and border tint.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-ui-sdf-rounded-box-material
 */
/**
 * @begin build-ui-sdf-rounded-box-material
 * @summary Constructs an MD_UI BLEND_Translucent UMaterial computing a 2D signed distance field rounded rectangle with smooth border blending.
 * @topic CodeMode
 */
FString TargetDir = "/Game/UI/Materials";
FString AssetName = "M_UI_SdfRoundedBox";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create UI SDF rounded-box material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.MaterialDomain = EMaterialDomain::MD_UI;
	Material.BlendMode = EBlendMode::BLEND_Translucent;

	UMaterialExpressionTextureCoordinate UvNode = Cast<UMaterialExpressionTextureCoordinate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureCoordinate::StaticClass(), -1400, 0));
	UMaterialExpressionConstant2Vector HalfOffset = Cast<UMaterialExpressionConstant2Vector>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionConstant2Vector::StaticClass(), -1400, 120));
	HalfOffset.R = 0.5f;
	HalfOffset.G = 0.5f;

	UMaterialExpressionSubtract CenteredUv = Cast<UMaterialExpressionSubtract>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSubtract::StaticClass(), -1200, 40));
	UMaterialEditingLibrary::ConnectMaterialExpressions(UvNode, "", CenteredUv, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(HalfOffset, "", CenteredUv, "B");

	UMaterialExpressionAbs AbsUv = Cast<UMaterialExpressionAbs>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionAbs::StaticClass(), -1040, 40));
	UMaterialEditingLibrary::ConnectMaterialExpressions(CenteredUv, "", AbsUv, "");

	UMaterialExpressionScalarParameter CornerRadius = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1200, 220));
	CornerRadius.ParameterName = n"CornerRadius";
	CornerRadius.DefaultValue = 0.12f;
	CornerRadius.Group = n"Shape";

	UMaterialExpressionSubtract HalfExtentMinusR = Cast<UMaterialExpressionSubtract>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSubtract::StaticClass(), -1020, 220));
	HalfExtentMinusR.ConstA = 0.48f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(CornerRadius, "", HalfExtentMinusR, "B");

	UMaterialExpressionSubtract DistVec = Cast<UMaterialExpressionSubtract>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSubtract::StaticClass(), -840, 80));
	UMaterialEditingLibrary::ConnectMaterialExpressions(AbsUv, "", DistVec, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(HalfExtentMinusR, "", DistVec, "B");

	UMaterialExpressionConstant ZeroConst = Cast<UMaterialExpressionConstant>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionConstant::StaticClass(), -840, 220));
	ZeroConst.R = 0.0f;

	UMaterialExpressionMax ClampedDistVec = Cast<UMaterialExpressionMax>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMax::StaticClass(), -680, 100));
	UMaterialEditingLibrary::ConnectMaterialExpressions(DistVec, "", ClampedDistVec, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ZeroConst, "", ClampedDistVec, "B");

	UMaterialExpressionDistance CornerLength = Cast<UMaterialExpressionDistance>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionDistance::StaticClass(), -520, 100));
	UMaterialEditingLibrary::ConnectMaterialExpressions(ClampedDistVec, "", CornerLength, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ZeroConst, "", CornerLength, "B");

	UMaterialExpressionSubtract SignedDist = Cast<UMaterialExpressionSubtract>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSubtract::StaticClass(), -360, 140));
	UMaterialEditingLibrary::ConnectMaterialExpressions(CornerLength, "", SignedDist, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(CornerRadius, "", SignedDist, "B");

	UMaterialExpressionScalarParameter EdgeSoftness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -360, 280));
	EdgeSoftness.ParameterName = n"EdgeSoftness";
	EdgeSoftness.DefaultValue = 0.006f;
	EdgeSoftness.Group = n"Shape";

	UMaterialExpressionSmoothStep OuterMaskRaw = Cast<UMaterialExpressionSmoothStep>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSmoothStep::StaticClass(), -180, 160));
	OuterMaskRaw.ConstMin = 0.0f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(EdgeSoftness, "", OuterMaskRaw, "Max");
	UMaterialEditingLibrary::ConnectMaterialExpressions(SignedDist, "", OuterMaskRaw, "Value");

	UMaterialExpressionOneMinus ShapeOpacity = Cast<UMaterialExpressionOneMinus>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionOneMinus::StaticClass(), -20, 160));
	UMaterialEditingLibrary::ConnectMaterialExpressions(OuterMaskRaw, "", ShapeOpacity, "");
	UMaterialEditingLibrary::ConnectMaterialProperty(ShapeOpacity, "", EMaterialProperty::MP_Opacity);

	UMaterialExpressionScalarParameter BorderWidth = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -360, -140));
	BorderWidth.ParameterName = n"BorderWidth";
	BorderWidth.DefaultValue = -0.025f;
	BorderWidth.Group = n"Border";

	UMaterialExpressionSmoothStep BorderMask = Cast<UMaterialExpressionSmoothStep>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSmoothStep::StaticClass(), -180, -120));
	BorderMask.ConstMax = 0.0f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(BorderWidth, "", BorderMask, "Min");
	UMaterialEditingLibrary::ConnectMaterialExpressions(SignedDist, "", BorderMask, "Value");

	UMaterialExpressionVectorParameter FillColor = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -360, -340));
	FillColor.ParameterName = n"FillColor";
	FillColor.DefaultValue = FLinearColor(0.05f, 0.07f, 0.10f, 1.0f);
	FillColor.Group = n"Colors";

	UMaterialExpressionVectorParameter BorderColor = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -360, -240));
	BorderColor.ParameterName = n"BorderColor";
	BorderColor.DefaultValue = FLinearColor(0.20f, 0.78f, 1.0f, 1.0f);
	BorderColor.Group = n"Colors";

	UMaterialExpressionLinearInterpolate FinalColor = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -20, -220));
	UMaterialEditingLibrary::ConnectMaterialExpressions(FillColor, "RGB", FinalColor, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(BorderColor, "RGB", FinalColor, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(BorderMask, "", FinalColor, "Alpha");
	UMaterialEditingLibrary::ConnectMaterialProperty(FinalColor, "", EMaterialProperty::MP_EmissiveColor);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetStringField("materialDomain", "MD_UI");
	Report.SetNumberField("expressionCount", NodeCount);

	Log(f"Created UI SDF rounded-box material {Material.GetPathName()} with {NodeCount} nodes.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

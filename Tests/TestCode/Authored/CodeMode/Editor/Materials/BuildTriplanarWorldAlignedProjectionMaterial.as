/**
 * @version v1
 * @summary Builds a triplanar world-aligned projection material using WorldPosition, VertexNormalWS blend weights, and three shared-wrap texture samples.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-triplanar-world-aligned-projection-material
 */
/**
 * @begin build-triplanar-world-aligned-projection-material
 * @summary Constructs a triplanar projection UMaterial blending XY, XZ, and YZ world-space UV projections by sharpened VertexNormalWS weights.
 * @topic CodeMode
 */
FString TargetDir = "/Game/Materials/Environment";
FString AssetName = "M_WorldAligned_Triplanar";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetDir, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Unable to create triplanar material at {TargetDir}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.BlendMode = EBlendMode::BLEND_Opaque;
	Material.SetShadingModel(EMaterialShadingModel::MSM_DefaultLit);

	UMaterialExpressionWorldPosition WorldPos = Cast<UMaterialExpressionWorldPosition>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionWorldPosition::StaticClass(), -1400, -240));
	UMaterialExpressionScalarParameter WorldTileSize = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1400, -100));
	WorldTileSize.ParameterName = n"WorldTileSizeCm";
	WorldTileSize.DefaultValue = 256.0f;
	WorldTileSize.Group = n"Triplanar";

	UMaterialExpressionDivide ScaledPos = Cast<UMaterialExpressionDivide>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionDivide::StaticClass(), -1160, -200));
	UMaterialEditingLibrary::ConnectMaterialExpressions(WorldPos, "", ScaledPos, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(WorldTileSize, "", ScaledPos, "B");

	UMaterialExpressionComponentMask MaskXY = Cast<UMaterialExpressionComponentMask>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionComponentMask::StaticClass(), -960, -380));
	MaskXY.R = true;
	MaskXY.G = true;
	MaskXY.B = false;
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScaledPos, "", MaskXY, "");

	UMaterialExpressionComponentMask MaskXZ = Cast<UMaterialExpressionComponentMask>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionComponentMask::StaticClass(), -960, -200));
	MaskXZ.R = true;
	MaskXZ.G = false;
	MaskXZ.B = true;
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScaledPos, "", MaskXZ, "");

	UMaterialExpressionComponentMask MaskYZ = Cast<UMaterialExpressionComponentMask>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionComponentMask::StaticClass(), -960, -20));
	MaskYZ.R = false;
	MaskYZ.G = true;
	MaskYZ.B = true;
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScaledPos, "", MaskYZ, "");

	UMaterialExpressionTextureSampleParameter2D SampleXY = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -700, -400));
	SampleXY.ParameterName = n"TriplanarBaseColor";
	SampleXY.Group = n"Triplanar";
	SampleXY.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialExpressions(MaskXY, "", SampleXY, "UVs");

	UMaterialExpressionTextureSampleParameter2D SampleXZ = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -700, -180));
	SampleXZ.ParameterName = n"TriplanarBaseColor";
	SampleXZ.Group = n"Triplanar";
	SampleXZ.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialExpressions(MaskXZ, "", SampleXZ, "UVs");

	UMaterialExpressionTextureSampleParameter2D SampleYZ = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -700, 40));
	SampleYZ.ParameterName = n"TriplanarBaseColor";
	SampleYZ.Group = n"Triplanar";
	SampleYZ.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialExpressions(MaskYZ, "", SampleYZ, "UVs");

	UMaterialExpressionVertexNormalWS VertexNormal = Cast<UMaterialExpressionVertexNormalWS>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVertexNormalWS::StaticClass(), -1160, 260));
	UMaterialExpressionAbs AbsNormal = Cast<UMaterialExpressionAbs>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionAbs::StaticClass(), -960, 260));
	UMaterialEditingLibrary::ConnectMaterialExpressions(VertexNormal, "", AbsNormal, "");

	UMaterialExpressionScalarParameter BlendSharpness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -960, 380));
	BlendSharpness.ParameterName = n"BlendSharpness";
	BlendSharpness.DefaultValue = 4.0f;
	BlendSharpness.Group = n"Triplanar";

	UMaterialExpressionPower SharpWeights = Cast<UMaterialExpressionPower>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionPower::StaticClass(), -760, 280));
	UMaterialEditingLibrary::ConnectMaterialExpressions(AbsNormal, "", SharpWeights, "Base");
	UMaterialEditingLibrary::ConnectMaterialExpressions(BlendSharpness, "", SharpWeights, "Exp");

	UMaterialExpressionComponentMask WeightX = Cast<UMaterialExpressionComponentMask>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionComponentMask::StaticClass(), -540, 220));
	WeightX.R = true;
	WeightX.G = false;
	WeightX.B = false;
	UMaterialEditingLibrary::ConnectMaterialExpressions(SharpWeights, "", WeightX, "");

	UMaterialExpressionComponentMask WeightZ = Cast<UMaterialExpressionComponentMask>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionComponentMask::StaticClass(), -540, 340));
	WeightZ.R = false;
	WeightZ.G = false;
	WeightZ.B = true;
	UMaterialEditingLibrary::ConnectMaterialExpressions(SharpWeights, "", WeightZ, "");

	UMaterialExpressionSaturate ClampX = Cast<UMaterialExpressionSaturate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSaturate::StaticClass(), -380, 220));
	UMaterialEditingLibrary::ConnectMaterialExpressions(WeightX, "", ClampX, "");

	UMaterialExpressionSaturate ClampZ = Cast<UMaterialExpressionSaturate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionSaturate::StaticClass(), -380, 340));
	UMaterialEditingLibrary::ConnectMaterialExpressions(WeightZ, "", ClampZ, "");

	UMaterialExpressionLinearInterpolate SideBlend = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -360, -140));
	UMaterialEditingLibrary::ConnectMaterialExpressions(SampleXZ, "RGB", SideBlend, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(SampleYZ, "RGB", SideBlend, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ClampX, "", SideBlend, "Alpha");

	UMaterialExpressionLinearInterpolate FinalTriplanar = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -140, -240));
	UMaterialEditingLibrary::ConnectMaterialExpressions(SideBlend, "", FinalTriplanar, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(SampleXY, "RGB", FinalTriplanar, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ClampZ, "", FinalTriplanar, "Alpha");
	UMaterialEditingLibrary::ConnectMaterialProperty(FinalTriplanar, "", EMaterialProperty::MP_BaseColor);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 NodeCount = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetNumberField("expressionCount", NodeCount);
	Report.SetStringField("samplerSource", "SSM_Wrap_WorldGroupSettings");

	Log(f"Built triplanar world-aligned material {Material.GetPathName()} with {NodeCount} expressions.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

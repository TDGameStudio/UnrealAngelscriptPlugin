/**
 * @version v1
 * @summary Builds a reusable PBR master material with BaseColor, packed ORM, and Normal texture parameters wired to standard material outputs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * build-pbr-master-material-with-orm-textures
 */
/**
 * @begin build-pbr-master-material-with-orm-textures
 * @summary Creates a PBR master UMaterial with UV tiling, tinted BaseColor, packed ORM channel splits, and FlattenNormal intensity control.
 * @topic CodeMode
 */
FString TargetPackagePath = "/Game/Materials/Master";
FString AssetName = "M_Master_PBR_ORM";
UMaterial Material = Cast<UMaterial>(UAssetToolsStatics::CreateAsset(AssetName, TargetPackagePath, UMaterial::StaticClass(), nullptr));

if (Material == nullptr)
{
	Error(f"Failed to create master material asset at {TargetPackagePath}/{AssetName}.");
	FJsonObject FailReport;
	FailReport.SetBoolField("created", false);
	FailReport.SetStringField("assetPath", f"{TargetPackagePath}/{AssetName}");
	CodeMode::SetResultJson(FailReport.SaveToString(false));
}
else
{
	Material.Modify();
	Material.MaterialDomain = EMaterialDomain::MD_Surface;
	Material.BlendMode = EBlendMode::BLEND_Opaque;
	Material.SetShadingModel(EMaterialShadingModel::MSM_DefaultLit);

	UMaterialExpressionTextureCoordinate TexCoord = Cast<UMaterialExpressionTextureCoordinate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureCoordinate::StaticClass(), -1200, -100));
	UMaterialExpressionScalarParameter UvTiling = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -1200, 40));
	UvTiling.ParameterName = n"UVTiling";
	UvTiling.DefaultValue = 1.0f;
	UvTiling.Group = n"01_UV";

	UMaterialExpressionMultiply ScaledUv = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -960, -40));
	UMaterialEditingLibrary::ConnectMaterialExpressions(TexCoord, "", ScaledUv, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(UvTiling, "", ScaledUv, "B");

	UMaterialExpressionTextureSampleParameter2D BaseColorTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -700, -320));
	BaseColorTex.ParameterName = n"BaseColorMap";
	BaseColorTex.Group = n"02_BaseColor";
	BaseColorTex.SamplerType = EMaterialSamplerType::SAMPLERTYPE_Color;
	BaseColorTex.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScaledUv, "", BaseColorTex, "UVs");

	UMaterialExpressionVectorParameter BaseColorTint = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -700, -120));
	BaseColorTint.ParameterName = n"BaseColorTint";
	BaseColorTint.DefaultValue = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);
	BaseColorTint.Group = n"02_BaseColor";

	UMaterialExpressionMultiply TintedBaseColor = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -380, -240));
	UMaterialEditingLibrary::ConnectMaterialExpressions(BaseColorTex, "RGB", TintedBaseColor, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(BaseColorTint, "RGB", TintedBaseColor, "B");
	UMaterialEditingLibrary::ConnectMaterialProperty(TintedBaseColor, "", EMaterialProperty::MP_BaseColor);

	UMaterialExpressionTextureSampleParameter2D OrmTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -700, 120));
	OrmTex.ParameterName = n"ORMMap";
	OrmTex.Group = n"03_Surface";
	OrmTex.SamplerType = EMaterialSamplerType::SAMPLERTYPE_LinearColor;
	OrmTex.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScaledUv, "", OrmTex, "UVs");

	UMaterialExpressionScalarParameter RoughnessMult = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -480, 180));
	RoughnessMult.ParameterName = n"RoughnessMultiplier";
	RoughnessMult.DefaultValue = 1.0f;
	RoughnessMult.Group = n"03_Surface";

	UMaterialExpressionMultiply RoughnessMul = Cast<UMaterialExpressionMultiply>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionMultiply::StaticClass(), -260, 140));
	UMaterialEditingLibrary::ConnectMaterialExpressions(OrmTex, "G", RoughnessMul, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(RoughnessMult, "", RoughnessMul, "B");

	UMaterialExpressionClamp RoughnessClamp = Cast<UMaterialExpressionClamp>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionClamp::StaticClass(), -120, 140));
	RoughnessClamp.MinDefault = 0.04f;
	RoughnessClamp.MaxDefault = 0.98f;
	UMaterialEditingLibrary::ConnectMaterialExpressions(RoughnessMul, "", RoughnessClamp, "");

	UMaterialEditingLibrary::ConnectMaterialProperty(OrmTex, "R", EMaterialProperty::MP_AmbientOcclusion);
	UMaterialEditingLibrary::ConnectMaterialProperty(RoughnessClamp, "", EMaterialProperty::MP_Roughness);
	UMaterialEditingLibrary::ConnectMaterialProperty(OrmTex, "B", EMaterialProperty::MP_Metallic);

	UMaterialExpressionTextureSampleParameter2D NormalTex = Cast<UMaterialExpressionTextureSampleParameter2D>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSampleParameter2D::StaticClass(), -700, 420));
	NormalTex.ParameterName = n"NormalMap";
	NormalTex.Group = n"04_Normal";
	NormalTex.SamplerType = EMaterialSamplerType::SAMPLERTYPE_Normal;
	NormalTex.SamplerSource = ESamplerSourceMode::SSM_Wrap_WorldGroupSettings;
	UMaterialEditingLibrary::ConnectMaterialExpressions(ScaledUv, "", NormalTex, "UVs");

	UMaterialExpressionScalarParameter NormalFlatness = Cast<UMaterialExpressionScalarParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionScalarParameter::StaticClass(), -480, 520));
	NormalFlatness.ParameterName = n"NormalFlatness";
	NormalFlatness.DefaultValue = 0.0f;
	NormalFlatness.Group = n"04_Normal";

	UMaterialExpressionVectorParameter FlatUpNormal = Cast<UMaterialExpressionVectorParameter>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionVectorParameter::StaticClass(), -480, 620));
	FlatUpNormal.ParameterName = n"FlatNormalReference";
	FlatUpNormal.DefaultValue = FLinearColor(0.0f, 0.0f, 1.0f, 1.0f);
	FlatUpNormal.Group = n"04_Normal";

	UMaterialExpressionLinearInterpolate FlattenedNormal = Cast<UMaterialExpressionLinearInterpolate>(
		UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionLinearInterpolate::StaticClass(), -220, 460));
	UMaterialEditingLibrary::ConnectMaterialExpressions(NormalTex, "RGB", FlattenedNormal, "A");
	UMaterialEditingLibrary::ConnectMaterialExpressions(FlatUpNormal, "RGB", FlattenedNormal, "B");
	UMaterialEditingLibrary::ConnectMaterialExpressions(NormalFlatness, "", FlattenedNormal, "Alpha");
	UMaterialEditingLibrary::ConnectMaterialProperty(FlattenedNormal, "", EMaterialProperty::MP_Normal);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	int32 TotalNodes = UMaterialEditingLibrary::GetNumMaterialExpressions(Material);
	FJsonObject Report;
	Report.SetBoolField("created", true);
	Report.SetStringField("materialPath", Material.GetPathName());
	Report.SetNumberField("expressionCount", TotalNodes);
	Report.SetStringField("shadingModel", "MSM_DefaultLit");

	Log(f"Constructed PBR ORM master material {Material.GetPathName()} with {TotalNodes} expressions.");
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */

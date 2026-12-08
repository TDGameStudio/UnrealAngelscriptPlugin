/**
 * @version v1
 * @summary Audits TextureSampleParameter2D nodes across project materials for missing default textures and assigns matching engine fallback textures.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * fix-missing-mat-param-default-textures
 */
/**
 * @begin fix-missing-mat-param-default-textures
 * @summary Finds TextureSampleParameter2D nodes with null Texture defaults and binds DefaultDiffuse, DefaultNormal, or WhiteSquareTexture by SamplerType.
 * @topic CodeMode
 */
UTexture FallbackDiffuse = Cast<UTexture>(UEditorAssetSubsystem::Get().LoadAsset("/Engine/EngineResources/DefaultTexture"));
UTexture FallbackNormal = Cast<UTexture>(UEditorAssetSubsystem::Get().LoadAsset("/Engine/EngineMaterials/DefaultNormal"));
UTexture FallbackLinear = Cast<UTexture>(UEditorAssetSubsystem::Get().LoadAsset("/Engine/EngineResources/WhiteSquareTexture"));

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials"), Assets, true);

FJsonArray FixedEntries;
int32 AuditedMaterials = 0;
int32 TotalFixedParams = 0;

for (int32 MatIdx = 0; MatIdx < Assets.Num(); ++MatIdx)
{
	UMaterial Material = Cast<UMaterial>(Assets[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedMaterials += 1;
	TArray<UMaterialExpression> Expressions = MaterialGraphAudit::GetAllMaterialExpressions(Material);
	int32 FixedInMat = 0;

	for (int32 ExprIdx = 0; ExprIdx < Expressions.Num(); ++ExprIdx)
	{
		UMaterialExpressionTextureSampleParameter2D TexParam = Cast<UMaterialExpressionTextureSampleParameter2D>(Expressions[ExprIdx]);
		if (TexParam == nullptr || TexParam.Texture != nullptr)
		{
			continue;
		}

		UTexture Replacement = FallbackDiffuse;
		FString FallbackLabel = "DefaultTexture";
		if (TexParam.SamplerType == EMaterialSamplerType::SAMPLERTYPE_Normal)
		{
			Replacement = FallbackNormal;
			FallbackLabel = "DefaultNormal";
		}
		else if (TexParam.SamplerType == EMaterialSamplerType::SAMPLERTYPE_LinearColor || TexParam.SamplerType == EMaterialSamplerType::SAMPLERTYPE_LinearGrayscale)
		{
			Replacement = FallbackLinear;
			FallbackLabel = "WhiteSquareTexture";
		}

		if (Replacement == nullptr)
		{
			continue;
		}

		if (FixedInMat == 0)
		{
			Material.Modify();
		}
		TexParam.Modify();
		TexParam.Texture = Replacement;
		FixedInMat += 1;
		TotalFixedParams += 1;

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetStringField("parameterName", FString::Format("{}", TexParam.ParameterName));
		Entry.SetStringField("assignedFallback", FallbackLabel);
		FixedEntries.AddObject(Entry);
	}

	if (FixedInMat > 0)
	{
		UMaterialEditingLibrary::RecompileMaterial(Material);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedMaterials);
Report.SetNumberField("fixedNullTextureParams", TotalFixedParams);
Report.SetArrayField("fixes", FixedEntries);

UE_LOGFMT(LogAngelscript, Log, "Assigned fallback textures to {} null TextureSampleParameter2D nodes across {} materials.", TotalFixedParams, AuditedMaterials);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

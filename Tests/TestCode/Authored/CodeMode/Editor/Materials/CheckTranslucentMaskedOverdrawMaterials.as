/**
 * @version v1
 * @summary Flags translucent, additive, and masked materials that combine high pixel shader cost with two-sided or surface per-pixel lighting.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-translucent-masked-overdraw-materials
 */
/**
 * @begin check-translucent-masked-overdraw-materials
 * @summary Inspects non-opaque UMaterial assets for high-cost translucency lighting modes, two-sided rendering, and instruction counts above 180.
 * @topic CodeMode
 */
int32 TranslucentInstructionLimit = 180;
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FJsonArray OverdrawRisks;
int32 NonOpaqueCount = 0;

for (int32 Index = 0; Index < Materials.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", Materials[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterial Material = Cast<UMaterial>(Materials[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	if (Material.BlendMode == EBlendMode::BLEND_Opaque)
	{
		continue;
	}

	NonOpaqueCount += 1;
	FMaterialShaderStats Stats = MaterialAudit::GetShaderStats(Material, EShaderPlatform::SP_PCD3D_SM6);
	bool bExpensiveLighting = Material.TranslucencyLightingMode == ETranslucencyLightingMode::TLM_SurfacePerPixelLighting;
	bool bHeavyPixelShader = Stats.BasePassPixelShaderInstructions > TranslucentInstructionLimit;

	if (bExpensiveLighting || bHeavyPixelShader || (Material.TwoSided && Material.BlendMode == EBlendMode::BLEND_Translucent))
	{
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetStringField("blendMode", FString::Format("{}", Material.BlendMode));
		Entry.SetBoolField("twoSided", Material.TwoSided);
		Entry.SetBoolField("surfacePerPixelLighting", bExpensiveLighting);
		Entry.SetNumberField("pixelInstructions", Stats.BasePassPixelShaderInstructions);
		OverdrawRisks.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("nonOpaqueMaterialsAudited", NonOpaqueCount);
Report.SetNumberField("overdrawRiskCount", OverdrawRisks.Num());
Report.SetArrayField("overdrawRisks", OverdrawRisks);

if (OverdrawRisks.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Identified {} non-opaque materials with high GPU overdraw risk.", OverdrawRisks.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} non-opaque materials passed overdraw complexity checks.", NonOpaqueCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

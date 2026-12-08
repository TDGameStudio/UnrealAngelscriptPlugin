/**
 * @version v1
 * @summary Audits Base Pass texture sampler counts and vertex-to-pixel interpolator scalar usage across project materials using FMaterialStatsUtils.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * inspect-material-sampler-and-tex-interp-limits
 */
/**
 * @begin inspect-material-sampler-and-tex-interp-limits
 * @summary Queries FMaterialStatsUtils sampler counts and interpolator counts for /Game materials and flags shaders near hardware limits.
 * @topic CodeMode
 */
int32 MaxTextureSamplers = 12;
int32 MaxInterpolatorScalars = 24;

TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FJsonArray OverLimitMaterials;
int32 InspectedCount = 0;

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

	InspectedCount += 1;
	FMaterialShaderStats Stats = MaterialAudit::GetShaderStats(Material, EShaderPlatform::SP_PCD3D_SM6);

	if (Stats.TextureSamplers > MaxTextureSamplers || Stats.InterpolatorScalars > MaxInterpolatorScalars)
	{
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("textureSamplers", Stats.TextureSamplers);
		Entry.SetNumberField("virtualTextureLookups", Stats.VirtualTextureLookups);
		Entry.SetNumberField("interpolatorScalars", Stats.InterpolatorScalars);
		Entry.SetStringField("recommendation", "Convert texture samplers to Shared:Wrap or pack masks into fewer channels.");
		OverLimitMaterials.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedMaterials", InspectedCount);
Report.SetNumberField("maxTextureSamplers", MaxTextureSamplers);
Report.SetNumberField("maxInterpolatorScalars", MaxInterpolatorScalars);
Report.SetNumberField("overLimitCount", OverLimitMaterials.Num());
Report.SetArrayField("overLimitMaterials", OverLimitMaterials);

if (OverLimitMaterials.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} materials exceeding {} texture samplers or {} interpolator scalars.", OverLimitMaterials.Num(), MaxTextureSamplers, MaxInterpolatorScalars);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} materials passed texture sampler and interpolator scalar budgets.", InspectedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

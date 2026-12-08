/**
 * @version v1
 * @summary Audits material texture sampler counts via FMaterialStatsUtils to catch materials exceeding hardware sampler limits or skipping shared samplers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * inspect-material-texture-sampler-budget
 */
/**
 * @begin inspect-material-texture-sampler-budget
 * @summary Inspects Base Pass texture sampler counts and non-shared sampler nodes across materials to enforce the 16-sampler hardware ceiling.
 * @topic CodeMode
 */
int32 MaxTextureSamplers = 12;
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FJsonArray SamplerViolations;
int32 AuditedCount = 0;
int32 SharedSamplerOpportunities = 0;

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

	AuditedCount += 1;
	FMaterialShaderStats Stats = MaterialAudit::GetShaderStats(Material, EShaderPlatform::SP_PCD3D_SM6);
	int32 TotalSamplers = Stats.TextureSamplers;
	int32 NonSharedSamplers = Stats.FromTextureAssetSamplerCount;

	if (NonSharedSamplers > 4)
	{
		SharedSamplerOpportunities += 1;
	}

	if (TotalSamplers > MaxTextureSamplers || NonSharedSamplers > 6)
	{
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("totalSamplers", TotalSamplers);
		Entry.SetNumberField("nonSharedSamplers", NonSharedSamplers);
		Entry.SetNumberField("virtualTextureSamplers", Stats.VirtualTextureSamplers);
		SamplerViolations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("maxRecommendedSamplers", MaxTextureSamplers);
Report.SetNumberField("auditedMaterials", AuditedCount);
Report.SetNumberField("violationCount", SamplerViolations.Num());
Report.SetNumberField("sharedSamplerOpportunities", SharedSamplerOpportunities);
Report.SetArrayField("violations", SamplerViolations);

if (SamplerViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} materials with excessive texture samplers or unshared sampler states.", SamplerViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} materials stay within the {}-sampler budget.", AuditedCount, MaxTextureSamplers);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

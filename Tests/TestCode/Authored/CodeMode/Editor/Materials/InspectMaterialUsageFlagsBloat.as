/**
 * @version v1
 * @summary Audits material usage flags such as bUsedWithSkeletalMesh and bUsedWithNiagaraSprites to eliminate unnecessary shader permutation sets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * inspect-material-usage-flags-bloat
 */
/**
 * @begin inspect-material-usage-flags-bloat
 * @summary Counts enabled UMaterial usage flags per asset and flags materials with four or more usage flags multiplying shader compile times.
 * @topic CodeMode
 */
int32 MaxRecommendedUsageFlags = 3;
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FJsonArray BloatedMaterials;
int32 AuditedCount = 0;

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
	TArray<FString> EnabledFlags;
	if (Material.bUsedWithSkeletalMesh) EnabledFlags.Add("SkeletalMesh");
	if (Material.bUsedWithNiagaraSprites) EnabledFlags.Add("NiagaraSprites");
	if (Material.bUsedWithNiagaraMeshParticles) EnabledFlags.Add("NiagaraMeshParticles");
	if (Material.bUsedWithInstancedStaticMeshes) EnabledFlags.Add("InstancedStaticMeshes");
	if (Material.bUsedWithSplineMeshes) EnabledFlags.Add("SplineMeshes");
	if (Material.bUsedWithLandscape) EnabledFlags.Add("Landscape");
	if (Material.bUsedWithCloth) EnabledFlags.Add("Cloth");
	if (Material.bUsedWithNanite) EnabledFlags.Add("Nanite");

	if (EnabledFlags.Num() > MaxRecommendedUsageFlags)
	{
		FJsonArray FlagList;
		for (int32 FlagIdx = 0; FlagIdx < EnabledFlags.Num(); ++FlagIdx)
		{
			FlagList.AddString(EnabledFlags[FlagIdx]);
		}

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("enabledUsageFlagCount", EnabledFlags.Num());
		Entry.SetArrayField("enabledFlags", FlagList);
		BloatedMaterials.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("maxRecommendedUsageFlags", MaxRecommendedUsageFlags);
Report.SetNumberField("auditedMaterials", AuditedCount);
Report.SetNumberField("bloatedMaterialCount", BloatedMaterials.Num());
Report.SetArrayField("bloatedMaterials", BloatedMaterials);

UE_LOGFMT(LogAngelscript, Log, "Found {} materials with more than {} enabled usage flags.", BloatedMaterials.Num(), MaxRecommendedUsageFlags);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

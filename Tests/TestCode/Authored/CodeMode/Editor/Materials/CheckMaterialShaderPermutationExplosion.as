/**
 * @version v1
 * @summary Audits master materials for shader permutation explosion caused by excessive usage flags combined with static switch parameters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-material-shader-permutation-explosion
 */
/**
 * @begin check-material-shader-permutation-explosion
 * @summary Evaluates UMaterial usage flag counts and static switch parameter counts to flag master materials exceeding 512 estimated permutations.
 * @topic CodeMode
 */
int32 MaxEstimatedPermutations = 512;
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FJsonArray ExplodingMaterials;
int32 InspectedCount = 0;
int32 PeakPermutations = 0;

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
	FMaterialPermutationAudit PermAudit = MaterialAudit::EstimateShaderPermutations(Material);
	if (PermAudit.EstimatedShaderPermutations > PeakPermutations)
	{
		PeakPermutations = PermAudit.EstimatedShaderPermutations;
	}

	if (PermAudit.EstimatedShaderPermutations > MaxEstimatedPermutations)
	{
		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("enabledUsageFlagCount", PermAudit.EnabledUsageFlagCount);
		Entry.SetNumberField("staticSwitchCount", PermAudit.StaticSwitchCount);
		Entry.SetNumberField("estimatedShaderPermutations", PermAudit.EstimatedShaderPermutations);
		Entry.SetBoolField("usedWithSkeletalMesh", PermAudit.bUsedWithSkeletalMesh);
		Entry.SetBoolField("usedWithNanite", PermAudit.bUsedWithNanite);
		Entry.SetBoolField("usedWithNiagara", PermAudit.bUsedWithNiagara);
		ExplodingMaterials.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedMaterials", InspectedCount);
Report.SetNumberField("maxEstimatedPermutations", MaxEstimatedPermutations);
Report.SetNumberField("peakEstimatedPermutations", PeakPermutations);
Report.SetNumberField("explodingMaterialCount", ExplodingMaterials.Num());
Report.SetArrayField("explodingMaterials", ExplodingMaterials);

if (ExplodingMaterials.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} master materials exceeding {} estimated shader permutations (peak: {}).", ExplodingMaterials.Num(), MaxEstimatedPermutations, PeakPermutations);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} master materials stayed under {} estimated shader permutations.", InspectedCount, MaxEstimatedPermutations);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Evaluates Master Materials and MaterialInstances for static switch parameter counts that cause exponential console shader permutation and PSO cache bloat.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-console-shdr-permutation-explosion-swit
 */
/**
 * @begin check-console-shdr-permutation-explosion-swit
 * @summary Audits /Game/Materials Master Materials for > 6 StaticSwitchParameters and measures unique static switch combinations actually used by child MaterialInstances.
 * @topic CodeMode
 */
TArray<FAssetData> MaterialAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials"), MaterialAssets, true);

const int32 MaxStaticSwitchesPerMaster = 6;
const int32 MaxUniquePermutationsPerMaster = 32;
int32 MasterMaterialsScanned = 0;
int32 HighSwitchMasters = 0;
int32 HighPermutationMasters = 0;
FJsonArray PermutationHotspots;

for (int32 Index = 0; Index < MaterialAssets.Num(); ++Index)
{
	FAssetData Asset = MaterialAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Material"))
	{
		continue;
	}

	UMaterial Mat = Cast<UMaterial>(Asset.GetAsset());
	if (Mat == nullptr)
	{
		continue;
	}

	MasterMaterialsScanned += 1;
	int32 StaticSwitchCount = 0;
	int32 ObservedUniqueCombos = 0;
	int32 EstimatedShaderCount = 0;
	MaterialAudit::GetStaticSwitchPermutationStats(Mat, StaticSwitchCount, ObservedUniqueCombos, EstimatedShaderCount);

	bool bTooManySwitches = StaticSwitchCount > MaxStaticSwitchesPerMaster;
	bool bTooManyCombos = ObservedUniqueCombos > MaxUniquePermutationsPerMaster;

	if (bTooManySwitches)
	{
		HighSwitchMasters += 1;
	}
	if (bTooManyCombos)
	{
		HighPermutationMasters += 1;
	}

	if (bTooManySwitches || bTooManyCombos)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Hit.SetNumberField("staticSwitchCount", StaticSwitchCount);
		Hit.SetNumberField("observedUniqueCombos", ObservedUniqueCombos);
		Hit.SetNumberField("estimatedShaderCount", EstimatedShaderCount);
		PermutationHotspots.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("masterMaterialsScanned", MasterMaterialsScanned);
Report.SetNumberField("highSwitchMasterCount", HighSwitchMasters);
Report.SetNumberField("highPermutationMasterCount", HighPermutationMasters);
Report.SetArrayField("permutationHotspots", PermutationHotspots);

if (PermutationHotspots.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Console shader permutation audit flagged {} master materials with excessive static switch combinations.", PermutationHotspots.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Console shader permutation audit passed across {} master materials.", MasterMaterialsScanned);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

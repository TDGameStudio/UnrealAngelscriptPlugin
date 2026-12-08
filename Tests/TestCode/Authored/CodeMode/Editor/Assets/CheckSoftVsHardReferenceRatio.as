/**
 * @version v1
 * @summary Audits hard versus soft reference ratios across gameplay Blueprints and DataAssets to identify packages causing synchronous load spikes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-soft-vs-hard-reference-ratio
 */
/**
 * @begin check-soft-vs-hard-reference-ratio
 * @summary Queries hard and soft package dependencies under /Game/Gameplay/ and flags packages exceeding hard-reference thresholds or high hard-to-total ratios.
 * @topic CodeMode
 */
TArray<FAssetData> GameplayAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), GameplayAssets, true);

const int32 HardDepWarningThreshold = 25;
const float64 MaxHardRatioThreshold = 0.85;

FAssetRegistryDependencyOptions HardOptions;
HardOptions.bIncludeHardPackageReferences = true;
HardOptions.bIncludeSoftPackageReferences = false;

FAssetRegistryDependencyOptions SoftOptions;
SoftOptions.bIncludeHardPackageReferences = false;
SoftOptions.bIncludeSoftPackageReferences = true;

TSet<FName> Evaluated;
FJsonArray HeavyHardPackages;
int32 TotalHardEdges = 0;
int32 TotalSoftEdges = 0;

for (int32 Index = 0; Index < GameplayAssets.Num(); ++Index)
{
	FName PkgName = GameplayAssets[Index].PackageName;
	if (Evaluated.Contains(PkgName))
	{
		continue;
	}
	Evaluated.Add(PkgName);

	TArray<FName> HardDeps;
	TArray<FName> SoftDeps;
	IAssetRegistry::GetDependencies(PkgName, HardOptions, HardDeps);
	IAssetRegistry::GetDependencies(PkgName, SoftOptions, SoftDeps);

	TotalHardEdges += HardDeps.Num();
	TotalSoftEdges += SoftDeps.Num();

	int32 Combined = HardDeps.Num() + SoftDeps.Num();
	float64 HardRatio = Combined > 0 ? float64(HardDeps.Num()) / float64(Combined) : 0.0;

	if (HardDeps.Num() >= HardDepWarningThreshold && HardRatio >= MaxHardRatioThreshold)
	{
		FJsonObject Flagged;
		Flagged.SetStringField("packageName", FString::Format("{}", PkgName));
		Flagged.SetNumberField("hardDependencies", HardDeps.Num());
		Flagged.SetNumberField("softDependencies", SoftDeps.Num());
		Flagged.SetNumberField("hardRatio", HardRatio);
		HeavyHardPackages.AddObject(Flagged);
	}
}

int32 AllEdges = TotalHardEdges + TotalSoftEdges;
float64 GlobalHardRatio = AllEdges > 0 ? float64(TotalHardEdges) / float64(AllEdges) : 0.0;

FJsonObject Report;
Report.SetNumberField("packagesAudited", Evaluated.Num());
Report.SetNumberField("totalHardEdges", TotalHardEdges);
Report.SetNumberField("totalSoftEdges", TotalSoftEdges);
Report.SetNumberField("globalHardRatio", GlobalHardRatio);
Report.SetNumberField("flaggedCount", HeavyHardPackages.Num());
Report.SetArrayField("flaggedPackages", HeavyHardPackages);

if (HeavyHardPackages.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} gameplay packages with excessive hard reference ratios.", HeavyHardPackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} gameplay packages; global hard reference ratio is {}.", Evaluated.Num(), GlobalHardRatio);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

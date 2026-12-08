/**
 * @version v1
 * @summary Detects duplicate-named same-class assets across /Game/ and prepares a validated ObjectTools::ConsolidateObjects governance plan checking referencers and locks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ObjectTools
 *
 * govern-duplicate-asset-merge-with-object-tools
 */
/**
 * @begin govern-duplicate-asset-merge-with-object-tools
 * @summary Groups same-class duplicate asset names across /Game/, scores canonical survivors by 3-arg referencer count, and validates consolidation readiness for ObjectTools::ConsolidateObjects.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeSoftPackageReferences = true;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeSoftManagementReferences = false;
DepOptions.bIncludeHardManagementReferences = false;

TMap<FString, FName> CanonicalPkgByKey;
TMap<FString, int32> CanonicalRefCountByKey;
TMap<FString, int32> DuplicateCountByKey;
FJsonArray ConsolidationPlans;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData AssetData = Assets[Index];
	FString AssetKey = FString::Format("{}::{}", AssetData.AssetClassPath.AssetName, AssetData.AssetName);

	TArray<FName> Refs;
	IAssetRegistry::GetReferencers(AssetData.PackageName, DepOptions, Refs);
	int32 RefCount = Refs.Num();

	FName ExistingPkg;
	if (!CanonicalPkgByKey.Find(AssetKey, ExistingPkg))
	{
		CanonicalPkgByKey.Add(AssetKey, AssetData.PackageName);
		CanonicalRefCountByKey.Add(AssetKey, RefCount);
		DuplicateCountByKey.Add(AssetKey, 1);
	}
	else if (ExistingPkg != AssetData.PackageName)
	{
		DuplicateCountByKey[AssetKey] = DuplicateCountByKey[AssetKey] + 1;
		int32 ExistingRefs = CanonicalRefCountByKey[AssetKey];

		FName SurvivorPkg = (RefCount > ExistingRefs) ? AssetData.PackageName : ExistingPkg;
		FName ReplacePkg = (RefCount > ExistingRefs) ? ExistingPkg : AssetData.PackageName;
		if (RefCount > ExistingRefs)
		{
			CanonicalPkgByKey[AssetKey] = AssetData.PackageName;
			CanonicalRefCountByKey[AssetKey] = RefCount;
		}

		bool bCanCheckoutReplace = SourceControl::IsPackageModifiable(ReplacePkg);
		FJsonObject Plan;
		Plan.SetStringField("assetKey", AssetKey);
		Plan.SetStringField("canonicalSurvivor", FString::Format("{}", SurvivorPkg));
		Plan.SetStringField("duplicateToConsolidate", FString::Format("{}", ReplacePkg));
		Plan.SetNumberField("survivorReferencerCount", (RefCount > ExistingRefs) ? RefCount : ExistingRefs);
		Plan.SetNumberField("duplicateReferencerCount", (RefCount > ExistingRefs) ? ExistingRefs : RefCount);
		Plan.SetBoolField("readyForConsolidateObjects", bCanCheckoutReplace);
		ConsolidationPlans.AddObject(Plan);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", Assets.Num());
Report.SetNumberField("consolidationCandidatePairs", ConsolidationPlans.Num());
Report.SetArrayField("consolidationPlans", ConsolidationPlans);

if (ConsolidationPlans.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Consolidation governance identified {} duplicate same-class asset pairs for ObjectTools::ConsolidateObjects.", ConsolidationPlans.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No duplicate same-class asset names found across {} scanned assets.", Assets.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

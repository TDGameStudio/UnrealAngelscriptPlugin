/**
 * @version v1
 * @summary Audits UPrimaryDataAsset AssetBundle metadata to flag heavy soft references that lack explicit AssetBundles tags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetManagerInspect
 *
 * check-primary-data-asset-bundle-tagging
 */
/**
 * @begin check-primary-data-asset-bundle-tagging
 * @summary Extracts FAssetBundleData via UAssetManager::ExtractAssetBundleData and flags UPrimaryDataAsset assets with untagged soft references.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray UntaggedAssets;
int32 ScannedPrimaryAssets = 0;
int32 TotalBundlesFound = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UPrimaryDataAsset PrimaryAsset = Cast<UPrimaryDataAsset>(Assets[Index].GetAsset());
	if (PrimaryAsset == nullptr)
	{
		continue;
	}

	ScannedPrimaryAssets += 1;
	TArray<FPrimaryAssetBundleEntryInfo> BundleEntries;
	AssetManagerAudit::ExtractAssetBundles(PrimaryAsset, BundleEntries);
	TotalBundlesFound += BundleEntries.Num();

	TArray<FString> UntaggedSoftProps;
	AssetManagerAudit::FindUntaggedSoftProperties(PrimaryAsset, UntaggedSoftProps);

	if (UntaggedSoftProps.Num() > 0)
	{
		FJsonArray PropList;
		for (int32 PIdx = 0; PIdx < UntaggedSoftProps.Num(); ++PIdx)
		{
			PropList.AddString(UntaggedSoftProps[PIdx]);
		}

		FJsonObject Entry;
		Entry.SetStringField("assetPath", PrimaryAsset.GetPathName());
		Entry.SetStringField("primaryAssetId", PrimaryAsset.GetPrimaryAssetId().ToString());
		Entry.SetNumberField("bundleEntryCount", BundleEntries.Num());
		Entry.SetArrayField("untaggedSoftProperties", PropList);
		UntaggedAssets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPrimaryAssets", ScannedPrimaryAssets);
Report.SetNumberField("totalBundlesFound", TotalBundlesFound);
Report.SetNumberField("untaggedAssetCount", UntaggedAssets.Num());
Report.SetArrayField("untaggedAssets", UntaggedAssets);

if (UntaggedAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UPrimaryDataAsset instances with untagged soft references across {} assets.", UntaggedAssets.Num(), ScannedPrimaryAssets);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UPrimaryDataAsset instances properly tag their soft references into AssetBundles.", ScannedPrimaryAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

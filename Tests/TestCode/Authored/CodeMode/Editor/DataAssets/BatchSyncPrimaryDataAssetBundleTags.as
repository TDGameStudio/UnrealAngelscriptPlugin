/**
 * @version v1
 * @summary Rebuilds AssetBundle metadata on UPrimaryDataAsset packages and refreshes the UAssetManager primary asset directory.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetManagerInspect
 *
 * batch-sync-primary-data-asset-bundle-tags
 */
/**
 * @begin batch-sync-primary-data-asset-bundle-tags
 * @summary Updates stale AssetBundleData entries on /Game/Data/Items PrimaryDataAssets inside a transaction and calls RefreshPrimaryAssetDirectory.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Data/Items"), Assets, true);

FJsonArray UpdatedAssets;
int32 ScannedAssets = 0;

FScopedTransaction Transaction(FText::FromString("Batch Sync PrimaryDataAsset Bundle Tags"));

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UPrimaryDataAsset PrimaryAsset = Cast<UPrimaryDataAsset>(Assets[Index].GetAsset());
	if (PrimaryAsset == nullptr)
	{
		continue;
	}

	ScannedAssets += 1;
	int32 RebuiltEntryCount = 0;
	if (AssetManagerAudit::RebuildAssetBundleDataIfStale(PrimaryAsset, RebuiltEntryCount))
	{
		PrimaryAsset.Modify();
		PrimaryAsset.MarkPackageDirty();

		FJsonObject Entry;
		Entry.SetStringField("assetPath", PrimaryAsset.GetPathName());
		Entry.SetStringField("primaryAssetId", PrimaryAsset.GetPrimaryAssetId().ToString());
		Entry.SetNumberField("bundleEntryCount", RebuiltEntryCount);
		UpdatedAssets.AddObject(Entry);
	}
}

if (UpdatedAssets.Num() > 0)
{
	UAssetManager::Get().RefreshPrimaryAssetDirectory(false);
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", ScannedAssets);
Report.SetNumberField("updatedCount", UpdatedAssets.Num());
Report.SetArrayField("updatedAssets", UpdatedAssets);

UE_LOGFMT(LogAngelscript, Log, "Rebuilt stale AssetBundleData on {} of {} PrimaryDataAssets and refreshed the AssetManager directory.", UpdatedAssets.Num(), ScannedAssets);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Scan all /Game packages via IAssetRegistry::GetPackageDiskSize to flag oversized .uasset/.umap files exceeding 50 MB and tally bytes by class.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * profile-oversized-package-disk-footprint
 */
/**
 * @begin profile-oversized-package-disk-footprint
 * @summary Compute on-disk package sizes across /Game, report packages exceeding 50 MB, and aggregate total megabytes per asset class.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true, true);

const int64 OversizedThresholdBytes = 50 * 1024 * 1024;
TMap<FString, int64> BytesByClass;
FJsonArray OversizedPackages;
int64 TotalScannedBytes = 0;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);
	if (DiskBytes <= 0)
	{
		continue;
	}

	TotalScannedBytes += DiskBytes;
	FString ClassName = FString::Format("{}", Asset.AssetClassPath.GetAssetName());
	int64 PrevBytes = 0;
	BytesByClass.Find(ClassName, PrevBytes);
	BytesByClass.Add(ClassName, PrevBytes + DiskBytes);

	if (DiskBytes >= OversizedThresholdBytes)
	{
		FJsonObject Entry;
		Entry.SetStringField("package", FString::Format("{}", Asset.PackageName));
		Entry.SetStringField("assetClass", ClassName);
		Entry.SetNumberField("sizeMegabytes", float64(DiskBytes) / (1024.0 * 1024.0));
		OversizedPackages.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Oversized package ({} MB): {}", float64(DiskBytes) / (1024.0 * 1024.0), Asset.PackageName);
	}
}

FJsonObject ClassMegabytes;
for (auto& __Pair : BytesByClass)
{
	auto MapKey = __Pair.Key;
	auto MapValue = __Pair.Value;
	ClassMegabytes.SetNumberField(MapKey, float64(MapValue) / (1024.0 * 1024.0));
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", AllAssets.Num());
Report.SetNumberField("totalMegabytes", float64(TotalScannedBytes) / (1024.0 * 1024.0));
Report.SetNumberField("oversizedPackageCount", OversizedPackages.Num());
Report.SetObjectField("megabytesByClass", ClassMegabytes);
Report.SetArrayField("oversizedPackages", OversizedPackages);

UE_LOGFMT(LogAngelscript, Log, "Disk footprint audit scanned {} assets totaling {} MB.", AllAssets.Num(), float64(TotalScannedBytes) / (1024.0 * 1024.0));
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

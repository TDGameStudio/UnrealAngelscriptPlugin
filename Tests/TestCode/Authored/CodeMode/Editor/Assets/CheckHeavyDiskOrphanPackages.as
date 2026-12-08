/**
 * @version v1
 * @summary Combine AssetRegistry referencer queries with package disk size inspection to flag large unreferenced assets above 5 MB.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-heavy-disk-orphan-packages
 */
/**
 * @begin check-heavy-disk-orphan-packages
 * @summary Find unreferenced /Game packages whose on-disk footprint exceeds 5 MB and compute total reclaimable bytes.
 * @topic CodeMode
 */
TArray<FAssetData> AllGameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllGameAssets, true, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

const int64 MinBytesThreshold = 5 * 1024 * 1024;
int64 TotalReclaimableBytes = 0;
FJsonArray HeavyOrphans;

for (int32 Index = 0; Index < AllGameAssets.Num(); ++Index)
{
	FAssetData Asset = AllGameAssets[Index];
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Referencers);
	if (Referencers.Num() > 0)
	{
		continue;
	}

	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);
	if (DiskBytes >= MinBytesThreshold)
	{
		TotalReclaimableBytes += DiskBytes;
		FJsonObject Item;
		Item.SetStringField("package", FString::Format("{}", Asset.PackageName));
		Item.SetStringField("class", FString::Format("{}", Asset.AssetClassPath));
		Item.SetNumberField("diskBytes", float64(DiskBytes));
		HeavyOrphans.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", AllGameAssets.Num());
Report.SetNumberField("heavyOrphanCount", HeavyOrphans.Num());
Report.SetNumberField("reclaimableMegabytes", float64(TotalReclaimableBytes) / (1024.0 * 1024.0));
Report.SetArrayField("heavyOrphans", HeavyOrphans);

UE_LOGFMT(LogAngelscript, Log, "Found {} orphan packages >= 5 MB totaling {} MB.", HeavyOrphans.Num(), float64(TotalReclaimableBytes) / (1024.0 * 1024.0));
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

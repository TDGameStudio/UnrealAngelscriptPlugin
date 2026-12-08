/**
 * @version v1
 * @summary Audits bundled PrimaryDataAssets under /Game/Data/ to detect heavy texture or mesh hard dependencies that bypass AssetBundle lazy loading.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-primary-asset-bundle-reference-leaks
 */
/**
 * @begin check-primary-asset-bundle-reference-leaks
 * @summary Checks PrimaryDataAssets carrying AssetBundles tags and flags direct hard dependencies on heavy media packages exceeding 2 MB on disk.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> DataAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Data"), DataAssets, true);

const int64 HeavyDepBytesThreshold = 2 * 1024 * 1024;
int32 BundledAssetsAudited = 0;
FJsonArray BundleLeakFindings;

for (int32 Index = 0; Index < DataAssets.Num(); ++Index)
{
	FAssetData Asset = DataAssets[Index];
	FString BundlesTag;
	if (!IAssetRegistry::GetAssetTagValue(Asset, FName("AssetBundles"), BundlesTag) || BundlesTag.IsEmpty())
	{
		continue;
	}

	BundledAssetsAudited += 1;
	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(Asset.PackageName, DepOptions, DirectDeps);

	FJsonArray HeavyDeps;
	int64 TotalHeavyBytes = 0;
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FName DepPkg = DirectDeps[DepIdx];
		FString DepStr = FString::Format("{}", DepPkg);
		if (!DepStr.StartsWith("/Game/"))
		{
			continue;
		}

		int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(DepPkg);
		if (DiskBytes >= HeavyDepBytesThreshold)
		{
			TotalHeavyBytes += DiskBytes;
			FJsonObject DepObj;
			DepObj.SetStringField("dependencyPackage", DepStr);
			DepObj.SetNumberField("diskSizeKB", DiskBytes / 1024);
			HeavyDeps.AddObject(DepObj);
		}
	}

	if (HeavyDeps.Num() > 0)
	{
		FJsonObject Finding;
		Finding.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Finding.SetStringField("assetBundles", BundlesTag);
		Finding.SetNumberField("heavyHardDepCount", HeavyDeps.Num());
		Finding.SetNumberField("totalHeavyDepKB", TotalHeavyBytes / 1024);
		Finding.SetArrayField("heavyDependencies", HeavyDeps);
		BundleLeakFindings.AddObject(Finding);
	}
}

FJsonObject Report;
Report.SetNumberField("bundledAssetsAudited", BundledAssetsAudited);
Report.SetNumberField("leakingAssetCount", BundleLeakFindings.Num());
Report.SetArrayField("bundleLeaks", BundleLeakFindings);

if (BundleLeakFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} bundled PrimaryDataAssets with heavy direct hard dependencies.", BundleLeakFindings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} bundled PrimaryDataAssets are free of heavy hard-reference leaks.", BundledAssetsAudited);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

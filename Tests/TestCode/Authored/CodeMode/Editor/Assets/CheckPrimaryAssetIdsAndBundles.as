/**
 * @version v1
 * @summary Audits PrimaryDataAsset packages under /Game/Data/ using zero-load AssetRegistry tags to verify PrimaryAssetId registration and AssetBundle coverage.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-primary-asset-ids-and-bundles
 */
/**
 * @begin check-primary-asset-ids-and-bundles
 * @summary Reads PrimaryAssetType, PrimaryAssetName, and AssetBundles tags on data assets to flag missing primary IDs or unbundled heavy packages.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> DataAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Data", DataAssets, true);

int32 AuditedCount = 0;
int32 BundledAssetCount = 0;
FJsonArray MissingPrimaryId;
FJsonArray UnbundledHeavyAssets;

for (int32 Index = 0; Index < DataAssets.Num(); ++Index)
{
	FAssetData Asset = DataAssets[Index];
	FString ClassName = f"{Asset.AssetClassPath.AssetName}";
	if (!ClassName.Contains("DataAsset"))
	{
		continue;
	}

	AuditedCount += 1;

	FString PrimaryType;
	FString PrimaryName;
	FString BundlesStr;
	bool bHasType = IAssetRegistry::GetAssetTagValue(Asset, n"PrimaryAssetType", PrimaryType) && !PrimaryType.IsEmpty();
	bool bHasName = IAssetRegistry::GetAssetTagValue(Asset, n"PrimaryAssetName", PrimaryName) && !PrimaryName.IsEmpty();
	bool bHasBundles = IAssetRegistry::GetAssetTagValue(Asset, n"AssetBundles", BundlesStr) && !BundlesStr.IsEmpty();

	if (!bHasType || !bHasName)
	{
		FJsonObject MissingObj;
		MissingObj.SetStringField("packageName", f"{Asset.PackageName}");
		MissingObj.SetStringField("assetClass", ClassName);
		MissingPrimaryId.AddObject(MissingObj);
	}

	if (bHasBundles)
	{
		BundledAssetCount += 1;
	}
	else
	{
		TArray<FName> DirectDeps;
		IAssetRegistry::GetDependencies(Asset.PackageName, DepOptions, DirectDeps);
		if (DirectDeps.Num() >= 10)
		{
			FJsonObject HeavyObj;
			HeavyObj.SetStringField("packageName", f"{Asset.PackageName}");
			HeavyObj.SetStringField("primaryAssetId", f"{PrimaryType}:{PrimaryName}");
			HeavyObj.SetNumberField("directDependencyCount", DirectDeps.Num());
			UnbundledHeavyAssets.AddObject(HeavyObj);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("dataAssetsAudited", AuditedCount);
Report.SetNumberField("bundledAssetCount", BundledAssetCount);
Report.SetNumberField("missingPrimaryIdCount", MissingPrimaryId.Num());
Report.SetNumberField("unbundledHeavyCount", UnbundledHeavyAssets.Num());
Report.SetArrayField("missingPrimaryIds", MissingPrimaryId);
Report.SetArrayField("unbundledHeavyAssets", UnbundledHeavyAssets);

if (MissingPrimaryId.Num() > 0 || UnbundledHeavyAssets.Num() > 0)
{
	Warning(f"AssetManager audit found {MissingPrimaryId.Num()} missing PrimaryAssetIds and {UnbundledHeavyAssets.Num()} unbundled heavy DataAssets.");
}
else
{
	Log(f"All {AuditedCount} DataAssets have valid PrimaryAssetIds and bundle configuration.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

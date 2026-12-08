/**
 * @version v1
 * @summary Identifies orphaned USD-generated UE assets inside UUsdAssetCache packages that are no longer referenced by any active AUsdStageActor or level asset.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetRegistryTags
 *
 * check-usd-asset-cache-orphaned-gen-assets
 */
/**
 * @begin check-usd-asset-cache-orphaned-gen-assets
 * @summary Cross-references /Game/USD/AssetCache generated packages against AssetRegistry referencers and active stage cache maps to quantify orphan disk bloat.
 * @topic CodeMode
 */
TArray<FAssetData> CachedAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/USD/AssetCache"), CachedAssets, true);

TSet<FName> LiveStageOwnedPackages;
TArray<AActor> StageActors;
GetAllActorsOfClass(AUsdStageActor::StaticClass(), StageActors);

for (int32 StageIdx = 0; StageIdx < StageActors.Num(); ++StageIdx)
{
	AUsdStageActor StageActor = Cast<AUsdStageActor>(StageActors[StageIdx]);
	if (StageActor == nullptr)
	{
		continue;
	}

	TArray<FName> OwnedPackages;
	UsdStageAudit::GetCachedAssetPackageNames(StageActor, OwnedPackages);
	for (int32 PkgIdx = 0; PkgIdx < OwnedPackages.Num(); ++PkgIdx)
	{
		LiveStageOwnedPackages.Add(OwnedPackages[PkgIdx]);
	}
}

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeSoftPackageReferences = true;
RefOptions.bIncludeHardPackageReferences = true;

int32 TotalCachedChecked = 0;
int64 OrphanBytesTotal = 0;
TMap<FString, int32> OrphanCountByClass;
FJsonArray OrphanEntries;

for (int32 Index = 0; Index < CachedAssets.Num(); ++Index)
{
	FAssetData Asset = CachedAssets[Index];
	TotalCachedChecked += 1;

	if (LiveStageOwnedPackages.Contains(Asset.PackageName))
	{
		continue;
	}

	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Referencers);
	bool bHasExternalRef = false;
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		FString RefStr = FString::Format("{}", Referencers[RefIdx]);
		if (!RefStr.StartsWith("/Game/USD/AssetCache/"))
		{
			bHasExternalRef = true;
			break;
		}
	}

	if (bHasExternalRef)
	{
		continue;
	}

	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);
	OrphanBytesTotal += DiskBytes > 0 ? DiskBytes : 0;

	FString ClassName = FString::Format("{}", Asset.AssetClassPath.AssetName);
	int32 PrevCount = 0;
	if (OrphanCountByClass.Find(ClassName, PrevCount))
	{
		OrphanCountByClass[ClassName] = PrevCount + 1;
	}
	else
	{
		OrphanCountByClass.Add(ClassName, 1);
	}

	FJsonObject Entry;
	Entry.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
	Entry.SetStringField("assetClass", ClassName);
	Entry.SetNumberField("diskKB", float64(DiskBytes) / 1024.0);
	OrphanEntries.AddObject(Entry);
}

FJsonObject ClassSummary;
for (auto& __Pair : OrphanCountByClass)
{
	auto ClassKey = __Pair.Key;
	auto ClassCount = __Pair.Value;
	ClassSummary.SetNumberField(ClassKey, ClassCount);
}

FJsonObject Report;
Report.SetNumberField("cachedAssetsScanned", TotalCachedChecked);
Report.SetNumberField("activeStageOwnedPackages", LiveStageOwnedPackages.Num());
Report.SetNumberField("orphanAssetCount", OrphanEntries.Num());
Report.SetNumberField("reclaimableMB", float64(OrphanBytesTotal) / (1024.0 * 1024.0));
Report.SetObjectField("orphansByClass", ClassSummary);
Report.SetArrayField("orphans", OrphanEntries);

if (OrphanEntries.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} orphaned USD cache assets occupying {} MB.", OrphanEntries.Num(), OrphanBytesTotal / (1024 * 1024));
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "USD AssetCache hygiene clean: all {} cached assets are actively referenced.", TotalCachedChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

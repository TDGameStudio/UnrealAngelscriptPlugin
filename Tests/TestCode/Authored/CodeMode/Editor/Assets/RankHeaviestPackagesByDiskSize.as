/**
 * @version v1
 * @summary Ranks the top-N heaviest .uasset and .umap packages on disk under /Game/ and aggregates total disk footprint by asset class.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * rank-heaviest-packages-by-disk-size
 */
/**
 * @begin rank-heaviest-packages-by-disk-size
 * @summary Queries IAssetRegistry::GetPackageDiskSize across /Game/ packages to produce a top-20 heaviest file leaderboard and class byte totals.
 * @topic CodeMode
 */
TArray<FAssetData> GameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), GameAssets, true);

TSet<FName> SeenPackages;
TArray<FName> PackageNames;
TArray<FString> PackageClasses;
TArray<int64> PackageBytes;
TMap<FString, int64> BytesByClass;
int64 TotalBytes = 0;

for (int32 Index = 0; Index < GameAssets.Num(); ++Index)
{
	FAssetData Asset = GameAssets[Index];
	if (SeenPackages.Contains(Asset.PackageName))
	{
		continue;
	}
	SeenPackages.Add(Asset.PackageName);

	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);
	if (DiskBytes <= 0)
	{
		continue;
	}

	FString ClassName = FString::Format("{}", Asset.AssetClassPath.AssetName);
	PackageNames.Add(Asset.PackageName);
	PackageClasses.Add(ClassName);
	PackageBytes.Add(DiskBytes);
	TotalBytes += DiskBytes;

	int64 ExistingClassBytes = 0;
	if (BytesByClass.Find(ClassName, ExistingClassBytes))
	{
		BytesByClass[ClassName] = ExistingClassBytes + DiskBytes;
	}
	else
	{
		BytesByClass.Add(ClassName, DiskBytes);
	}
}

const int32 TopLimit = 20;
FJsonArray HeaviestPackages;
TSet<int32> Picked;

for (int32 Rank = 0; Rank < TopLimit && Rank < PackageNames.Num(); ++Rank)
{
	int32 BestIdx = -1;
	int64 BestSize = -1;
	for (int32 Idx = 0; Idx < PackageNames.Num(); ++Idx)
	{
		if (Picked.Contains(Idx))
		{
			continue;
		}
		if (PackageBytes[Idx] > BestSize)
		{
			BestSize = PackageBytes[Idx];
			BestIdx = Idx;
		}
	}

	if (BestIdx < 0)
	{
		break;
	}

	Picked.Add(BestIdx);
	FJsonObject Entry;
	Entry.SetNumberField("rank", Rank + 1);
	Entry.SetStringField("packageName", FString::Format("{}", PackageNames[BestIdx]));
	Entry.SetStringField("assetClass", PackageClasses[BestIdx]);
	Entry.SetNumberField("sizeBytes", float64(BestSize));
	Entry.SetNumberField("sizeMegabytes", float64(BestSize) / (1024.0 * 1024.0));
	HeaviestPackages.AddObject(Entry);
}

FJsonObject ClassMegabytes;
for (auto& __Pair : BytesByClass)
{
	auto MapKey = __Pair.Key;
	auto MapValue = __Pair.Value;
	ClassMegabytes.SetNumberField(MapKey, float64(MapValue) / (1024.0 * 1024.0));
}

FJsonObject Report;
Report.SetNumberField("packagesMeasured", PackageNames.Num());
Report.SetNumberField("totalMegabytes", float64(TotalBytes) / (1024.0 * 1024.0));
Report.SetArrayField("heaviestPackages", HeaviestPackages);
Report.SetObjectField("megabytesByClass", ClassMegabytes);

UE_LOGFMT(LogAngelscript, Log, "Measured {} packages totaling {} MB on disk.", PackageNames.Num(), float64(TotalBytes) / (1024.0 * 1024.0));
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

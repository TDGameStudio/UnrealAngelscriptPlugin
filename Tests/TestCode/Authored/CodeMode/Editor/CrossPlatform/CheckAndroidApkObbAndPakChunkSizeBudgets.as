/**
 * @version v1
 * @summary Aggregates package disk footprints per ChunkId against Android Google Play 200 MB base AAB/APK and 1 GB install-time Play Asset Delivery limits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-android-apk-obb-and-pak-chunk-size-budgets
 */
/**
 * @begin check-android-apk-obb-and-pak-chunk-size-budgets
 * @summary Tallies GetPackageDiskSize across Android pak chunks to detect base Chunk 0 overruns (> 200 MB) and individual OBB/PAD chunk overruns (> 512 MB).
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true);

const int64 AndroidBaseApkLimitBytes = 200 * 1024 * 1024;
const int64 AndroidPadChunkLimitBytes = 512 * 1024 * 1024;
const int64 AndroidInstallTimeTotalBytes = 1024 * 1024 * 1024;

TSet<FName> SeenPackages;
TMap<int32, int64> BytesByChunk;
int64 TotalInstallTimeBytes = 0;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	if (SeenPackages.Contains(Asset.PackageName))
	{
		continue;
	}
	SeenPackages.Add(Asset.PackageName);

	FString ChunkTag;
	int32 ChunkId = 0;
	if (IAssetRegistry::GetAssetTagValue(Asset, FName("ChunkId"), ChunkTag) && !ChunkTag.IsEmpty())
	{
		ChunkId = String::Conv_StringToInt(ChunkTag);
	}

	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);
	if (DiskBytes <= 0)
	{
		continue;
	}

	int64 PrevBytes = 0;
	if (BytesByChunk.Find(ChunkId, PrevBytes))
	{
		BytesByChunk[ChunkId] = PrevBytes + DiskBytes;
	}
	else
	{
		BytesByChunk.Add(ChunkId, DiskBytes);
	}

	if (ChunkId <= 3)
	{
		TotalInstallTimeBytes += DiskBytes;
	}
}

FJsonArray OverBudgetChunks;
int64 BaseChunkBytes = 0;
BytesByChunk.Find(0, BaseChunkBytes);

for (auto& __Pair : BytesByChunk)
{
	auto ChunkKey = __Pair.Key;
	auto ChunkBytes = __Pair.Value;
	int64 Limit = ChunkKey == 0 ? AndroidBaseApkLimitBytes : AndroidPadChunkLimitBytes;
	if (ChunkBytes > Limit)
	{
		FJsonObject Hit;
		Hit.SetNumberField("chunkId", ChunkKey);
		Hit.SetNumberField("sizeMB", float64(ChunkBytes) / (1024.0 * 1024.0));
		Hit.SetNumberField("limitMB", float64(Limit) / (1024.0 * 1024.0));
		OverBudgetChunks.AddObject(Hit);
	}
}

bool bInstallTimeOver = TotalInstallTimeBytes > AndroidInstallTimeTotalBytes;

FJsonObject Report;
Report.SetNumberField("uniquePackagesAudited", SeenPackages.Num());
Report.SetNumberField("chunkCount", BytesByChunk.Num());
Report.SetNumberField("baseChunkZeroMB", float64(BaseChunkBytes) / (1024.0 * 1024.0));
Report.SetNumberField("installTimeTotalMB", float64(TotalInstallTimeBytes) / (1024.0 * 1024.0));
Report.SetBoolField("exceedsInstallTimeBudget", bInstallTimeOver);
Report.SetArrayField("overBudgetChunks", OverBudgetChunks);

if (OverBudgetChunks.Num() > 0 || bInstallTimeOver)
{
	UE_LOGFMT(LogAngelscript, Warning, "Android APK/PAD chunk audit flagged {} oversized chunks (Chunk 0 = {} MB).", OverBudgetChunks.Num(), BaseChunkBytes / (1024 * 1024));
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Android APK/PAD chunk budgets passed across {} chunks (Chunk 0 = {} MB).", BytesByChunk.Num(), BaseChunkBytes / (1024 * 1024));
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

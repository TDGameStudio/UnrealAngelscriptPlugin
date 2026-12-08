/**
 * @version v1
 * @summary Computes the disk footprint of packages assigned to base pak Chunk 0 and breaks down storage consumption by asset class against the core install budget.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * profile-chunk-zero-core-footprint-budget
 */
/**
 * @begin profile-chunk-zero-core-footprint-budget
 * @summary Aggregates GetPackageDiskSize across all /Game/ packages tagged with ChunkId 0 and checks total footprint against a 512 MB base install budget.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true);

const int64 CoreBudgetBytes = 512 * 1024 * 1024;
TSet<FName> SeenPackages;
TMap<FString, int64> BytesByClass;
int64 TotalChunkZeroBytes = 0;
int32 ChunkZeroPackageCount = 0;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	if (SeenPackages.Contains(Asset.PackageName))
	{
		continue;
	}

	FString ChunkTag;
	bool bHasChunk = IAssetRegistry::GetAssetTagValue(Asset, FName("ChunkId"), ChunkTag) && !ChunkTag.IsEmpty();
	int32 ChunkId = bHasChunk ? String::Conv_StringToInt(ChunkTag) : 0;
	if (ChunkId != 0)
	{
		continue;
	}

	SeenPackages.Add(Asset.PackageName);
	ChunkZeroPackageCount += 1;

	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);
	if (DiskBytes <= 0)
	{
		continue;
	}

	TotalChunkZeroBytes += DiskBytes;
	FString ClassName = FString::Format("{}", Asset.AssetClassPath.AssetName);
	int64 PrevBytes = 0;
	if (BytesByClass.Find(ClassName, PrevBytes))
	{
		BytesByClass[ClassName] = PrevBytes + DiskBytes;
	}
	else
	{
		BytesByClass.Add(ClassName, DiskBytes);
	}
}

FJsonObject ClassBreakdownMB;
for (auto& __Pair : BytesByClass)
{
	auto MapKey = __Pair.Key;
	auto MapValue = __Pair.Value;
	ClassBreakdownMB.SetNumberField(MapKey, float64(MapValue) / (1024.0 * 1024.0));
}

bool bOverBudget = TotalChunkZeroBytes > CoreBudgetBytes;
FJsonObject Report;
Report.SetNumberField("chunkZeroPackages", ChunkZeroPackageCount);
Report.SetNumberField("totalChunkZeroMB", float64(TotalChunkZeroBytes) / (1024.0 * 1024.0));
Report.SetNumberField("budgetMB", float64(CoreBudgetBytes) / (1024.0 * 1024.0));
Report.SetBoolField("exceedsBudget", bOverBudget);
Report.SetObjectField("breakdownByClassMB", ClassBreakdownMB);

if (bOverBudget)
{
	UE_LOGFMT(LogAngelscript, Warning, "Base Chunk 0 footprint ({} MB) exceeds 512 MB core install budget.", TotalChunkZeroBytes / (1024 * 1024));
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Base Chunk 0 footprint ({} MB across {} packages) is within budget.", TotalChunkZeroBytes / (1024 * 1024), ChunkZeroPackageCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

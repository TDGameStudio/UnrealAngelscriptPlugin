/**
 * @version v1
 * @summary Verifies AssetManager pak chunk assignments on shipping maps and DLC data assets using zero-load AssetRegistry metadata tags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * verify-asset-manager-chunk-assignment
 */
/**
 * @begin verify-asset-manager-chunk-assignment
 * @summary Checks ChunkId AssetRegistry tags across /Game/DLC/ packages to detect unassigned or invalid negative chunk IDs and summarize chunk distribution.
 * @topic CodeMode
 */
TArray<FAssetData> DlcAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/DLC"), DlcAssets, true);

TMap<int32, int32> ChunkHistogram;
FJsonArray InvalidChunkAssets;
int32 ValidChunkAssets = 0;

for (int32 Index = 0; Index < DlcAssets.Num(); ++Index)
{
	FAssetData Asset = DlcAssets[Index];
	FString ChunkTag;
	bool bHasChunkTag = IAssetRegistry::GetAssetTagValue(Asset, FName("ChunkId"), ChunkTag) && !ChunkTag.IsEmpty();
	if (!bHasChunkTag)
	{
		FJsonObject Missing;
		Missing.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Missing.SetStringField("reason", "MissingChunkIdTag");
		InvalidChunkAssets.AddObject(Missing);
		continue;
	}

	int32 ChunkId = String::Conv_StringToInt(ChunkTag);
	if (ChunkId <= 0)
	{
		FJsonObject Invalid;
		Invalid.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Invalid.SetNumberField("chunkId", ChunkId);
		Invalid.SetStringField("reason", "NonPositiveDlcChunkId");
		InvalidChunkAssets.AddObject(Invalid);
		continue;
	}

	ValidChunkAssets += 1;
	int32 Existing = 0;
	if (ChunkHistogram.Find(ChunkId, Existing))
	{
		ChunkHistogram[ChunkId] = Existing + 1;
	}
	else
	{
		ChunkHistogram.Add(ChunkId, 1);
	}
}

FJsonObject ChunkCountsJson;
for (auto& __Pair : ChunkHistogram)
{
	auto MapKey = __Pair.Key;
	auto MapValue = __Pair.Value;
	ChunkCountsJson.SetNumberField(FString::Format("Chunk_{}", MapKey), MapValue);
}

FJsonObject Report;
Report.SetNumberField("dlcAssetsScanned", DlcAssets.Num());
Report.SetNumberField("validChunkAssets", ValidChunkAssets);
Report.SetNumberField("invalidChunkCount", InvalidChunkAssets.Num());
Report.SetObjectField("chunkDistribution", ChunkCountsJson);
Report.SetArrayField("invalidChunkAssets", InvalidChunkAssets);

if (InvalidChunkAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Chunk assignment audit flagged {} DLC assets with missing or invalid chunk IDs.", InvalidChunkAssets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} DLC assets have valid positive pak chunk assignments.", ValidChunkAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

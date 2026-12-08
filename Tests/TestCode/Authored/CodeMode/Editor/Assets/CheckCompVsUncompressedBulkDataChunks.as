/**
 * @version v1
 * @summary Audits bulk-data compression flags across /Game/ packages via FPackageReader to detect large uncompressed bulk chunks inflating disk and cook footprints.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BulkData
 *
 * check-comp-vs-uncompressed-bulk-data-chunks
 */
/**
 * @begin check-comp-vs-uncompressed-bulk-data-chunks
 * @summary Inspects FBulkDataInfo flags for BULKDATA_SerializeCompressed across /Game/ packages and flags uncompressed payloads over 1 MB.
 * @topic CodeMode
 */
const int64 UncompressedWarnBytes = 1024 * 1024;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TSet<FName> SeenPackages;
FJsonArray UncompressedOutliers;
int64 TotalCompressedBytes = 0;
int64 TotalUncompressedBytes = 0;
int32 CompressedChunkCount = 0;
int32 UncompressedChunkCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FName PackageName = Assets[Index].PackageName;
	if (SeenPackages.Contains(PackageName))
	{
		continue;
	}
	SeenPackages.Add(PackageName);

	FPackageReader Reader;
	if (!Reader.OpenPackageFile(PackageName))
	{
		continue;
	}

	TArray<FBulkDataInfo> BulkInfos;
	if (!Reader.ReadBulkDataInfoList(BulkInfos))
	{
		continue;
	}

	for (int32 b = 0; b < BulkInfos.Num(); ++b)
	{
		uint32 Flags = BulkInfos[b].BulkDataFlags;
		int64 SizeBytes = BulkInfos[b].SizeOnDisk;
		bool bCompressed = (Flags & BULKDATA_SerializeCompressed) != 0;

		if (bCompressed)
		{
			CompressedChunkCount += 1;
			TotalCompressedBytes += SizeBytes;
		}
		else
		{
			UncompressedChunkCount += 1;
			TotalUncompressedBytes += SizeBytes;

			if (SizeBytes > UncompressedWarnBytes)
			{
				FJsonObject Item;
				Item.SetStringField("packageName", FString::Format("{}", PackageName));
				Item.SetNumberField("bulkChunkIndex", b);
				Item.SetNumberField("uncompressedMB", float64(SizeBytes) / (1024.0 * 1024.0));
				Item.SetNumberField("rawBulkFlags", float64(Flags));
				UncompressedOutliers.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("compressedChunkCount", CompressedChunkCount);
Report.SetNumberField("uncompressedChunkCount", UncompressedChunkCount);
Report.SetNumberField("totalCompressedMB", float64(TotalCompressedBytes) / (1024.0 * 1024.0));
Report.SetNumberField("totalUncompressedMB", float64(TotalUncompressedBytes) / (1024.0 * 1024.0));
Report.SetNumberField("largeUncompressedOutlierCount", UncompressedOutliers.Num());
Report.SetArrayField("largeUncompressedOutliers", UncompressedOutliers);

if (UncompressedOutliers.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Bulk compression audit found {} uncompressed bulk chunks exceeding 1 MB.", UncompressedOutliers.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All large bulk payloads across {} packages are properly compressed.", SeenPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

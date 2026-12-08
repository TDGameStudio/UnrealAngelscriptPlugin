/**
 * @version v1
 * @summary Quantifies embedded editor thumbnail and header metadata byte overhead in /Game/ packages using FPackageFileSummary offsets from FPackageReader.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * profile-pkg-thumb-and-ed-only-payload-overhead
 */
/**
 * @begin profile-pkg-thumb-and-ed-only-payload-overhead
 * @summary Computes embedded thumbnail table bytes and header-to-file size ratios across /Game/ packages to identify assets bloated by high-res editor thumbnails.
 * @topic CodeMode
 */
const int64 ThumbnailWarnBytes = 512 * 1024;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TSet<FName> SeenPackages;
FJsonArray HeavyThumbnailPackages;
int64 TotalThumbnailBytes = 0;
int64 TotalPackageDiskBytes = 0;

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

	FPackageFileSummary Summary = Reader.GetPackageFileSummary();
	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(PackageName);
	if (DiskBytes <= 0)
	{
		continue;
	}
	TotalPackageDiskBytes += DiskBytes;

	int64 ThumbOffset = Summary.ThumbnailTableOffset;
	int64 AssetRegistryOffset = Summary.AssetRegistryDataOffset;
	int64 EstimatedThumbBytes = 0;
	if (ThumbOffset > 0)
	{
		int64 EndOffset = (AssetRegistryOffset > ThumbOffset) ? AssetRegistryOffset : Summary.BulkDataStartOffset;
		if (EndOffset > ThumbOffset)
		{
			EstimatedThumbBytes = EndOffset - ThumbOffset;
		}
	}

	TotalThumbnailBytes += EstimatedThumbBytes;
	if (EstimatedThumbBytes > ThumbnailWarnBytes)
	{
		FJsonObject Item;
		Item.SetStringField("packageName", FString::Format("{}", PackageName));
		Item.SetNumberField("thumbnailKB", float64(EstimatedThumbBytes) / 1024.0);
		Item.SetNumberField("packageDiskKB", float64(DiskBytes) / 1024.0);
		Item.SetNumberField("thumbnailRatioPct", (float64(EstimatedThumbBytes) * 100.0) / float64(DiskBytes));
		HeavyThumbnailPackages.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("totalThumbnailMB", float64(TotalThumbnailBytes) / (1024.0 * 1024.0));
Report.SetNumberField("totalPackageDiskMB", float64(TotalPackageDiskBytes) / (1024.0 * 1024.0));
Report.SetNumberField("heavyThumbnailPackageCount", HeavyThumbnailPackages.Num());
Report.SetArrayField("heavyThumbnailPackages", HeavyThumbnailPackages);

if (HeavyThumbnailPackages.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} packages with embedded thumbnails exceeding 512 KB (total {} MB).", HeavyThumbnailPackages.Num(), TotalThumbnailBytes / (1024 * 1024));
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Thumbnail payload overhead across {} packages totals {} KB with no outliers.", SeenPackages.Num(), TotalThumbnailBytes / 1024);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

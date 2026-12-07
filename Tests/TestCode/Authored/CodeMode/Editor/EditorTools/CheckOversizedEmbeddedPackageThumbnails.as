/**
 * @version v1
 * @summary Audits compressed embedded thumbnail byte payloads inside uasset files to catch oversized thumbnails bloating repository size.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 * @topic Cap:ClangAutoBind
 *
 * check-oversized-embedded-package-thumbnails
 */
/**
 * @begin check-oversized-embedded-package-thumbnails
 * @summary Reads embedded FThumbnailMap compressed sizes via FPackageReader without loading assets and flags thumbnails exceeding 128 KB.
 * @topic CodeMode
 */
FName AuditRoot = n"/Game";
int32 MaxThumbnailBytes = 131072;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(AuditRoot, Assets, true);

TSet<FName> VisitedPackages;
int64 TotalThumbnailBytes = 0;
int32 PackagesWithThumbnails = 0;
FJsonArray OversizedEntries;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	FName PkgName = Assets[Idx].PackageName;
	if (VisitedPackages.Contains(PkgName))
	{
		continue;
	}
	VisitedPackages.Add(PkgName);

	FPackageThumbnailSummary ThumbSummary = PackageReader::ReadPackageThumbnailSummary(PkgName);
	if (ThumbSummary.ThumbnailCount <= 0)
	{
		continue;
	}

	PackagesWithThumbnails += 1;
	TotalThumbnailBytes += ThumbSummary.TotalCompressedBytes;

	if (ThumbSummary.TotalCompressedBytes > MaxThumbnailBytes)
	{
		FJsonObject Offender;
		Offender.SetStringField("packageName", f"{PkgName}");
		Offender.SetNumberField("thumbnailCount", ThumbSummary.ThumbnailCount);
		Offender.SetNumberField("compressedBytes", ThumbSummary.TotalCompressedBytes);
		Offender.SetNumberField("compressedKB", float(ThumbSummary.TotalCompressedBytes) / 1024.0f);
		Offender.SetNumberField("maxWidth", ThumbSummary.MaxWidth);
		Offender.SetNumberField("maxHeight", ThumbSummary.MaxHeight);
		OversizedEntries.AddObject(Offender);
	}
}

FJsonObject Report;
Report.SetStringField("auditRoot", f"{AuditRoot}");
Report.SetNumberField("uniquePackagesScanned", VisitedPackages.Num());
Report.SetNumberField("packagesWithThumbnails", PackagesWithThumbnails);
Report.SetNumberField("totalThumbnailMB", float(TotalThumbnailBytes) / (1024.0f * 1024.0f));
Report.SetNumberField("maxAllowedKB", float(MaxThumbnailBytes) / 1024.0f);
Report.SetNumberField("oversizedCount", OversizedEntries.Num());
Report.SetArrayField("oversizedPackages", OversizedEntries);

if (OversizedEntries.Num() > 0)
{
	Warning(f"Embedded thumbnail audit found {OversizedEntries.Num()} packages exceeding {MaxThumbnailBytes / 1024} KB (total {float(TotalThumbnailBytes) / (1024.0f * 1024.0f)} MB).");
}
else
{
	Log(f"Embedded thumbnail audit passed across {PackagesWithThumbnails} packages ({float(TotalThumbnailBytes) / (1024.0f * 1024.0f)} MB total).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

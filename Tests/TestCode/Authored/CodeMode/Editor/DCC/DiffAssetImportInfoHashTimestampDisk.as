/**
 * @version v1
 * @summary Compares FAssetImportInfo MD5 file hashes and timestamps against live on-disk DCC source files to detect stale UE assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * diff-asset-import-info-hash-timestamp-disk
 */
/**
 * @begin diff-asset-import-info-hash-timestamp-disk
 * @summary Computes live MD5 hashes and modification timestamps for source files referenced by /Game/Art assets to separate true content changes from timestamp-only touches.
 * @topic CodeMode
 */
TArray<FAssetData> ArtAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art"), ArtAssets, true);

FJsonArray StaleAssets;
int32 AuditedAssets = 0;
int32 Md5ChangedCount = 0;
int32 TimestampOnlyChangedCount = 0;

for (int32 Index = 0; Index < ArtAssets.Num(); ++Index)
{
	UObject Asset = ArtAssets[Index].GetAsset();
	if (Asset == nullptr)
	{
		continue;
	}

	FSourceFileSyncDiff Diff = ReimportAudit::DiffSourceFileMd5AndTimestamp(Asset);
	if (!Diff.bHasImportData || !Diff.bSourceFileExists)
	{
		continue;
	}

	AuditedAssets += 1;
	if (Diff.bMd5Differs)
	{
		Md5ChangedCount += 1;
	}
	else if (Diff.bTimestampNewerOnDisk)
	{
		TimestampOnlyChangedCount += 1;
	}

	if (Diff.bMd5Differs || Diff.bTimestampNewerOnDisk)
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", Asset.GetPathName());
		Entry.SetStringField("sourceFile", Diff.ResolvedSourcePath);
		Entry.SetStringField("storedMd5", Diff.StoredMd5Hex);
		Entry.SetStringField("diskMd5", Diff.DiskMd5Hex);
		Entry.SetBoolField("md5Differs", Diff.bMd5Differs);
		Entry.SetBoolField("timestampNewerOnDisk", Diff.bTimestampNewerOnDisk);
		StaleAssets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedAssets", AuditedAssets);
Report.SetNumberField("md5ChangedCount", Md5ChangedCount);
Report.SetNumberField("timestampOnlyChangedCount", TimestampOnlyChangedCount);
Report.SetArrayField("staleAssets", StaleAssets);

UE_LOGFMT(LogAngelscript, Log, "Diffed {} assets against disk: {} have changed MD5 hashes and {} have timestamp-only updates.", AuditedAssets, Md5ChangedCount, TimestampOnlyChangedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

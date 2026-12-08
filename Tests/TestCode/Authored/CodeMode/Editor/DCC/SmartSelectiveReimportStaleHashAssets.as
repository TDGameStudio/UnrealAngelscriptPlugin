/**
 * @version v1
 * @summary Selectively reimports only assets whose on-disk source file MD5 hash differs from stored FAssetImportInfo using FReimportManager.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * smart-selective-reimport-stale-hash-assets
 */
/**
 * @begin smart-selective-reimport-stale-hash-assets
 * @summary Scans /Game/Art/Characters for true MD5-stale assets and triggers headless FReimportManager reimports while skipping unchanged assets.
 * @topic CodeMode
 */
TArray<FAssetData> CharacterAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art/Characters"), CharacterAssets, true);

FJsonArray ReimportedList;
int32 SkippedUpToDate = 0;
int32 ReimportSucceeded = 0;
int32 ReimportFailed = 0;

for (int32 Index = 0; Index < CharacterAssets.Num(); ++Index)
{
	UObject Asset = CharacterAssets[Index].GetAsset();
	if (Asset == nullptr)
	{
		continue;
	}

	FSourceFileSyncDiff Diff = ReimportAudit::DiffSourceFileMd5AndTimestamp(Asset);
	if (!Diff.bHasImportData || !Diff.bSourceFileExists || !Diff.bMd5Differs)
	{
		SkippedUpToDate += 1;
		continue;
	}

	bool bSuccess = ReimportAudit::ReimportAssetHeadless(Asset, false);
	if (bSuccess)
	{
		ReimportSucceeded += 1;
	}
	else
	{
		ReimportFailed += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("assetPath", Asset.GetPathName());
	Entry.SetStringField("sourceFile", Diff.ResolvedSourcePath);
	Entry.SetStringField("newMd5", Diff.DiskMd5Hex);
	Entry.SetBoolField("reimportSucceeded", bSuccess);
	ReimportedList.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("skippedUpToDateCount", SkippedUpToDate);
Report.SetNumberField("reimportSucceededCount", ReimportSucceeded);
Report.SetNumberField("reimportFailedCount", ReimportFailed);
Report.SetArrayField("reimportedAssets", ReimportedList);

UE_LOGFMT(LogAngelscript, Log, "Smart selective reimport complete: {} succeeded, {} failed, {} skipped as up-to-date.", ReimportSucceeded, ReimportFailed, SkippedUpToDate);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

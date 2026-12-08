/**
 * @version v1
 * @summary Scans UAssetImportData and FAssetImportInfo source file records across /Game/Art to report missing, broken, or user-local DCC source paths.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * check-asset-import-data-missing-or-broken
 */
/**
 * @begin check-asset-import-data-missing-or-broken
 * @summary Checks resolved source file paths on StaticMesh, SkeletalMesh, and Texture2D assets for nonexistent or non-portable local user paths.
 * @topic CodeMode
 */
TArray<FAssetData> ArtAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art"), ArtAssets, true);

FJsonArray BrokenSources;
int32 AuditedAssets = 0;
int32 MissingFileCount = 0;
int32 UserLocalPathCount = 0;

for (int32 Index = 0; Index < ArtAssets.Num(); ++Index)
{
	UObject Asset = ArtAssets[Index].GetAsset();
	if (Asset == nullptr)
	{
		continue;
	}

	UAssetImportData ImportData = ReimportAudit::GetAssetImportData(Asset);
	if (ImportData == nullptr)
	{
		continue;
	}

	AuditedAssets += 1;
	FString ResolvedPath = ImportData.GetFirstFilename();
	if (ResolvedPath.IsEmpty())
	{
		continue;
	}

	bool bExistsOnDisk = FileSystem::FileExists(ResolvedPath);
	bool bContainsUserDrive = ResolvedPath.Contains(":/Users/") || ResolvedPath.Contains(":\\Users\\") || ResolvedPath.Contains("/Desktop/");

	if (!bExistsOnDisk)
	{
		MissingFileCount += 1;
	}
	if (bContainsUserDrive)
	{
		UserLocalPathCount += 1;
	}

	if (!bExistsOnDisk || bContainsUserDrive)
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", Asset.GetPathName());
		Entry.SetStringField("sourceFilePath", ResolvedPath);
		Entry.SetBoolField("existsOnDisk", bExistsOnDisk);
		Entry.SetBoolField("hasUserLocalPath", bContainsUserDrive);
		BrokenSources.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedImportedAssets", AuditedAssets);
Report.SetNumberField("missingFileCount", MissingFileCount);
Report.SetNumberField("userLocalPathCount", UserLocalPathCount);
Report.SetArrayField("brokenSources", BrokenSources);

UE_LOGFMT(LogAngelscript, Log, "Audited {} imported assets; found {} missing source files and {} user-local paths.", AuditedAssets, MissingFileCount, UserLocalPathCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

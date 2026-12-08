/**
 * @version v1
 * @summary Audits UAssetImportData source file paths and stored MD5 hashes across /Game/Art to detect stale assets whose DCC sources changed on disk without reimport.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ImportPipeline
 *
 * validate-asset-import-source-parity
 */
/**
 * @begin validate-asset-import-source-parity
 * @summary Compares FAssetImportInfo stored file hashes against current disk MD5 hashes for /Game/Art assets and flags missing, out-of-date, or personal-drive source paths.
 * @topic CodeMode
 */
TArray<FAssetData> ArtAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art"), ArtAssets, true);

FJsonArray StaleHashAssets;
FJsonArray MissingSourceAssets;
FJsonArray PersonalDrivePaths;
int32 AuditedWithImportData = 0;

for (int32 Index = 0; Index < ArtAssets.Num(); ++Index)
{
	FString SourceFilePath;
	FString StoredMD5;
	if (!ImportAudit::GetAssetImportSourceInfo(ArtAssets[Index], SourceFilePath, StoredMD5))
	{
		continue;
	}
	AuditedWithImportData += 1;

	if (SourceFilePath.Contains(":/Users/") || SourceFilePath.Contains(":\\Users\\"))
	{
		FJsonObject BadPath;
		BadPath.SetStringField("packageName", FString::Format("{}", ArtAssets[Index].PackageName));
		BadPath.SetStringField("sourcePath", SourceFilePath);
		PersonalDrivePaths.AddObject(BadPath);
	}

	if (!FileSystemAudit::FileExists(SourceFilePath))
	{
		if (MissingSourceAssets.Num() < 150)
		{
			FJsonObject Miss;
			Miss.SetStringField("packageName", FString::Format("{}", ArtAssets[Index].PackageName));
			Miss.SetStringField("missingSourcePath", SourceFilePath);
			MissingSourceAssets.AddObject(Miss);
		}
		continue;
	}

	FString DiskMD5;
	if (!StoredMD5.IsEmpty() && FileSystemAudit::ComputeFileMD5(SourceFilePath, DiskMD5))
	{
		if (!StoredMD5.Equals(DiskMD5, ESearchCase::IgnoreCase))
		{
			FJsonObject Stale;
			Stale.SetStringField("packageName", FString::Format("{}", ArtAssets[Index].PackageName));
			Stale.SetStringField("sourcePath", SourceFilePath);
			Stale.SetStringField("storedMD5", StoredMD5);
			Stale.SetStringField("diskMD5", DiskMD5);
			StaleHashAssets.AddObject(Stale);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedArtAssets", ArtAssets.Num());
Report.SetNumberField("assetsWithImportData", AuditedWithImportData);
Report.SetNumberField("staleMD5Count", StaleHashAssets.Num());
Report.SetNumberField("missingSourceCount", MissingSourceAssets.Num());
Report.SetNumberField("personalDrivePathCount", PersonalDrivePaths.Num());
Report.SetArrayField("staleHashAssets", StaleHashAssets);
Report.SetArrayField("missingSourceAssets", MissingSourceAssets);
Report.SetArrayField("personalDrivePaths", PersonalDrivePaths);

if (StaleHashAssets.Num() > 0 || PersonalDrivePaths.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Import source parity audit found {} stale-MD5 assets, {} missing sources, and {} personal-drive paths.", StaleHashAssets.Num(), MissingSourceAssets.Num(), PersonalDrivePaths.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified import source parity across {} /Game/Art assets.", AuditedWithImportData);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

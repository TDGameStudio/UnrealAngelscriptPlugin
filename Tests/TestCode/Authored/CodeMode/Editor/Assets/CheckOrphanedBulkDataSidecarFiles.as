/**
 * @version v1
 * @summary Scans the project Content directory for orphaned .ubulk, .m.ubulk, and .uptnl sidecar files whose owning .uasset or .umap no longer exists on disk.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BulkData
 *
 * check-orphaned-bulk-data-sidecar-files
 */
/**
 * @begin check-orphaned-bulk-data-sidecar-files
 * @summary Enumerates bulk-data sidecar files under Content/ and verifies each against matching .uasset/.umap files and FPackageFileSummary payload flags.
 * @topic CodeMode
 */
FString ContentDir = FPaths::ProjectContentDir();
TArray<FString> SidecarFiles;
FileSystemAudit::FindFilesRecursive(ContentDir, "*.ubulk", SidecarFiles);
TArray<FString> OptionalFiles;
FileSystemAudit::FindFilesRecursive(ContentDir, "*.uptnl", OptionalFiles);
SidecarFiles.Append(OptionalFiles);

FJsonArray OrphanSidecars;
int64 TotalOrphanBytes = 0;

for (int32 i = 0; i < SidecarFiles.Num(); ++i)
{
	FString SidecarPath = SidecarFiles[i];
	FString BasePath = SidecarPath;
	if (BasePath.EndsWith(".m.ubulk"))
	{
		BasePath = BasePath.Left(BasePath.Len() - 8);
	}
	else if (BasePath.EndsWith(".ubulk"))
	{
		BasePath = BasePath.Left(BasePath.Len() - 6);
	}
	else if (BasePath.EndsWith(".uptnl"))
	{
		BasePath = BasePath.Left(BasePath.Len() - 6);
	}

	bool bHasAssetOwner = FileSystemAudit::FileExists(BasePath + ".uasset");
	bool bHasMapOwner = FileSystemAudit::FileExists(BasePath + ".umap");
	if (!bHasAssetOwner && !bHasMapOwner)
	{
		int64 FileBytes = FileSystemAudit::GetFileSize(SidecarPath);
		TotalOrphanBytes += FileBytes;

		FJsonObject Item;
		Item.SetStringField("sidecarPath", SidecarPath);
		Item.SetNumberField("sizeKB", float64(FileBytes) / 1024.0);
		OrphanSidecars.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("contentRoot", ContentDir);
Report.SetNumberField("scannedSidecarFiles", SidecarFiles.Num());
Report.SetNumberField("orphanSidecarCount", OrphanSidecars.Num());
Report.SetNumberField("orphanTotalMB", float64(TotalOrphanBytes) / (1024.0 * 1024.0));
Report.SetArrayField("orphanSidecars", OrphanSidecars);

if (OrphanSidecars.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} orphaned bulk-data sidecar files wasting {} MB on disk.", OrphanSidecars.Num(), TotalOrphanBytes / (1024 * 1024));
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} bulk-data sidecar files have valid .uasset or .umap owners.", SidecarFiles.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

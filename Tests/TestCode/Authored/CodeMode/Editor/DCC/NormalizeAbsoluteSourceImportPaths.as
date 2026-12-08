/**
 * @version v1
 * @summary Normalizes hardcoded absolute DCC source paths in UAssetImportData to portable project-relative ArtSource paths.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * normalize-absolute-source-import-paths
 */
/**
 * @begin normalize-absolute-source-import-paths
 * @summary Rewrites machine-specific ArtSource absolute paths inside UAssetImportData into clean relative paths and marks modified assets dirty.
 * @topic CodeMode
 */
FString ProjectArtSourceRoot = FString::Format("{}ArtSource/", FPaths::ProjectDir());
TArray<FAssetData> ArtAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art"), ArtAssets, true);

FJsonArray UpdatedAssets;
int32 AuditedAssets = 0;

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
	FString RawPath = ImportData.GetFirstFilename();
	int32 MarkerIdx = RawPath.Find("ArtSource/", ESearchCase::IgnoreCase);
	if (MarkerIdx < 0)
	{
		continue;
	}

	FString RelativeSuffix = RawPath.RightChop(MarkerIdx + 10);
	FString CanonicalDiskPath = FString::Format("{}{}", ProjectArtSourceRoot, RelativeSuffix);

	if (RawPath != CanonicalDiskPath && FileSystem::FileExists(CanonicalDiskPath))
	{
		Asset.Modify();
		ImportData.UpdateFilenameOnly(CanonicalDiskPath);

		FJsonObject Entry;
		Entry.SetStringField("assetPath", Asset.GetPathName());
		Entry.SetStringField("previousPath", RawPath);
		Entry.SetStringField("normalizedPath", CanonicalDiskPath);
		UpdatedAssets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedAssets", AuditedAssets);
Report.SetNumberField("normalizedCount", UpdatedAssets.Num());
Report.SetArrayField("normalizedAssets", UpdatedAssets);

UE_LOGFMT(LogAngelscript, Log, "Normalized source import paths on {} of {} audited art assets.", UpdatedAssets.Num(), AuditedAssets);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Audits freshly imported meshes and textures in /Game/Staging/Imports/ for missing AssetImportData source traceability tags before promotion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * verify-batch-asset-import-staging-hygiene
 */
/**
 * @begin verify-batch-asset-import-staging-hygiene
 * @summary Scans /Game/Staging/Imports/ for StaticMesh, SkeletalMesh, and Texture2D assets lacking AssetImportData tags or exceeding single-package size limits.
 * @topic CodeMode
 */
TArray<FAssetData> StagedAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Staging/Imports"), StagedAssets, true);

const int64 MaxStagedBytes = 32 * 1024 * 1024;
int32 ImportableMediaCount = 0;
FJsonArray MissingImportSource;
FJsonArray OversizedImports;

for (int32 Index = 0; Index < StagedAssets.Num(); ++Index)
{
	FAssetData Asset = StagedAssets[Index];
	FName ClassName = Asset.AssetClassPath.AssetName;
	if (ClassName != FName("StaticMesh") && ClassName != FName("SkeletalMesh") && ClassName != FName("Texture2D"))
	{
		continue;
	}

	ImportableMediaCount += 1;
	FString ImportDataTag;
	bool bHasImportData = IAssetRegistry::GetAssetTagValue(Asset, FName("AssetImportData"), ImportDataTag) && !ImportDataTag.IsEmpty();
	if (!bHasImportData)
	{
		FJsonObject Missing;
		Missing.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Missing.SetStringField("assetClass", FString::Format("{}", ClassName));
		MissingImportSource.AddObject(Missing);
	}

	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);
	if (DiskBytes > MaxStagedBytes)
	{
		FJsonObject Heavy;
		Heavy.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Heavy.SetStringField("assetClass", FString::Format("{}", ClassName));
		Heavy.SetNumberField("diskSizeMB", float64(DiskBytes) / (1024.0 * 1024.0));
		OversizedImports.AddObject(Heavy);
	}
}

FJsonObject Report;
Report.SetNumberField("stagedMediaAudited", ImportableMediaCount);
Report.SetNumberField("missingImportDataCount", MissingImportSource.Num());
Report.SetNumberField("oversizedImportCount", OversizedImports.Num());
Report.SetArrayField("missingImportSource", MissingImportSource);
Report.SetArrayField("oversizedImports", OversizedImports);

if (MissingImportSource.Num() > 0 || OversizedImports.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Staging import hygiene flagged {} assets without AssetImportData and {} oversized packages.", MissingImportSource.Num(), OversizedImports.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} staged media assets have valid AssetImportData tags and compliant file sizes.", ImportableMediaCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

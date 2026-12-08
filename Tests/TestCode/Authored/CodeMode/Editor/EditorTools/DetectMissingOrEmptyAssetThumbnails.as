/**
 * @version v1
 * @summary Scans packages under a content folder to detect assets with missing, uncached, or zero-byte embedded thumbnails.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * detect-missing-or-empty-asset-thumbnails
 */
/**
 * @begin detect-missing-or-empty-asset-thumbnails
 * @summary Uses ThumbnailTools::LoadThumbnailsFromPackage to inspect FObjectThumbnail dimensions and compressed payload bytes across content assets.
 * @topic CodeMode
 */
FName ScanFolder = FName("/Game/Art/Props");
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(ScanFolder, Assets, true);

int32 AuditedAssets = 0;
int32 HealthyThumbnails = 0;
FJsonArray MissingOrEmpty;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	FAssetData Item = Assets[Idx];
	FString ClassName = FString::Format("{}", Item.AssetClassPath.AssetName);
	if (ClassName != "StaticMesh" && ClassName != "SkeletalMesh" && ClassName != "Material" && ClassName != "MaterialInstanceConstant" && ClassName != "Blueprint")
	{
		continue;
	}

	AuditedAssets += 1;
	FString ObjectFullName = FString::Format("{} {}", ClassName, Item.GetSoftObjectPath());
	FObjectThumbnail Thumb;
	bool bFound = ThumbnailTools::LoadThumbnailForAsset(Item, Thumb);

	if (!bFound || Thumb.IsEmpty() || Thumb.GetImageWidth() <= 0 || Thumb.GetImageHeight() <= 0)
	{
		FJsonObject Bad;
		Bad.SetStringField("packageName", FString::Format("{}", Item.PackageName));
		Bad.SetStringField("assetClass", ClassName);
		Bad.SetBoolField("thumbnailRecordFound", bFound);
		Bad.SetNumberField("width", bFound ? Thumb.GetImageWidth() : 0);
		Bad.SetNumberField("height", bFound ? Thumb.GetImageHeight() : 0);
		Bad.SetNumberField("compressedBytes", bFound ? Thumb.GetCompressedDataSize() : 0);
		MissingOrEmpty.AddObject(Bad);
	}
	else
	{
		HealthyThumbnails += 1;
	}
}

FJsonObject Report;
Report.SetStringField("scanFolder", FString::Format("{}", ScanFolder));
Report.SetNumberField("auditedAssets", AuditedAssets);
Report.SetNumberField("healthyThumbnails", HealthyThumbnails);
Report.SetNumberField("missingOrEmptyCount", MissingOrEmpty.Num());
Report.SetArrayField("missingOrEmptyThumbnails", MissingOrEmpty);

if (MissingOrEmpty.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Thumbnail audit found {} missing or empty thumbnails across {} visual assets.", MissingOrEmpty.Num(), AuditedAssets);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} visual assets in {} have valid cached thumbnails.", HealthyThumbnails, ScanFolder);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Inspects uncompressed RGBA pixel buffers of cached asset thumbnails to flag all-black, uniform-color, or corrupted previews.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:TexturePixelInspect
 * @topic Cap:ClangAutoBind
 *
 * detect-all-black-or-corrupted-asset-thumbnails
 */
/**
 * @begin detect-all-black-or-corrupted-asset-thumbnails
 * @summary Analyzes luminance variance and peak brightness of FObjectThumbnail pixel buffers under /Game/Art/ to catch broken black renders.
 * @topic CodeMode
 */
FName ScanFolder = FName("/Game/Art/Materials");
float AllBlackLuminanceCeiling = 0.015f;
float FlatColorVarianceCeiling = 0.0005f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(ScanFolder, Assets, true);

int32 AnalyzedCount = 0;
int32 AllBlackCount = 0;
int32 UniformFlatCount = 0;
FJsonArray CorruptedThumbnails;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	FAssetData Asset = Assets[Idx];
	FObjectThumbnail Thumb;
	if (!ThumbnailTools::LoadThumbnailForAsset(Asset, Thumb) || Thumb.IsEmpty())
	{
		continue;
	}

	AnalyzedCount += 1;
	FThumbnailPixelMetrics Metrics = ThumbnailTools::AnalyzeThumbnailPixels(Thumb);

	FString DefectKind = "";
	if (!Metrics.bDecodedValidRGBA)
	{
		DefectKind = "CorruptedCompressedBuffer";
	}
	else if (Metrics.MaxLuminance <= AllBlackLuminanceCeiling)
	{
		DefectKind = "AllBlackThumbnail";
		AllBlackCount += 1;
	}
	else if (Metrics.LuminanceVariance <= FlatColorVarianceCeiling)
	{
		DefectKind = "UniformFlatColor";
		UniformFlatCount += 1;
	}

	if (!DefectKind.IsEmpty())
	{
		FJsonObject Finding;
		Finding.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Finding.SetStringField("assetClass", FString::Format("{}", Asset.AssetClassPath.AssetName));
		Finding.SetStringField("defectKind", DefectKind);
		Finding.SetNumberField("meanLuminance", Metrics.MeanLuminance);
		Finding.SetNumberField("maxLuminance", Metrics.MaxLuminance);
		Finding.SetNumberField("luminanceVariance", Metrics.LuminanceVariance);
		Finding.SetNumberField("width", Thumb.GetImageWidth());
		Finding.SetNumberField("height", Thumb.GetImageHeight());
		CorruptedThumbnails.AddObject(Finding);
	}
}

FJsonObject Report;
Report.SetStringField("scanFolder", FString::Format("{}", ScanFolder));
Report.SetNumberField("analyzedThumbnails", AnalyzedCount);
Report.SetNumberField("allBlackCount", AllBlackCount);
Report.SetNumberField("uniformFlatCount", UniformFlatCount);
Report.SetNumberField("totalDefectiveCount", CorruptedThumbnails.Num());
Report.SetArrayField("defectiveThumbnails", CorruptedThumbnails);

if (CorruptedThumbnails.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Thumbnail pixel audit flagged {} defective previews ({} all-black, {} flat).", CorruptedThumbnails.Num(), AllBlackCount, UniformFlatCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Thumbnail pixel audit passed for all {} decoded previews in {}.", AnalyzedCount, ScanFolder);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

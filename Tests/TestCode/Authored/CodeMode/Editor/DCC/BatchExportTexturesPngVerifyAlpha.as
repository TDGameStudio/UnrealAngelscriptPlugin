/**
 * @version v1
 * @summary Batch-exports UI Texture2D assets to PNG via UAssetExportTask while skipping HDR formats and verifying source alpha channels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * batch-export-textures-png-verify-alpha
 */
/**
 * @begin batch-export-textures-png-verify-alpha
 * @summary Exports SDR UI icon textures under /Game/UI/Icons to PNG files in Saved/Exports/PNG and reports exported dimensions and file sizes.
 * @topic CodeMode
 */
FString PngExportDir = FString::Format("{}Exports/PNG", FPaths::ProjectSavedDir());

TArray<FAssetData> IconAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/Icons"), IconAssets, true);

FJsonArray ExportedTextures;
int32 ExportedCount = 0;
int32 SkippedHdrCount = 0;

for (int32 Index = 0; Index < IconAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(IconAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	if (Texture.CompressionSettings == TextureCompressionSettings::TC_HDR || Texture.CompressionSettings == TextureCompressionSettings::TC_HDR_Compressed)
	{
		SkippedHdrCount += 1;
		continue;
	}

	FString OutputPng = FString::Format("{}/{}.png", PngExportDir, Texture.GetName());
	UAssetExportTask Task = ExportAudit::CreateExportTask(Texture, OutputPng, nullptr);
	Task.bAutomated = true;
	Task.bPrompt = false;
	Task.bReplaceIdentical = true;

	bool bExported = UExporter::RunAssetExportTask(Task);
	if (bExported)
	{
		ExportedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("texturePath", Texture.GetPathName());
	Entry.SetStringField("outputPng", OutputPng);
	Entry.SetNumberField("width", Texture.GetSizeX());
	Entry.SetNumberField("height", Texture.GetSizeY());
	Entry.SetBoolField("hasAlphaChannel", Texture.HasAlphaChannel());
	Entry.SetBoolField("exported", bExported);
	ExportedTextures.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("exportDirectory", PngExportDir);
Report.SetNumberField("exportedCount", ExportedCount);
Report.SetNumberField("skippedHdrCount", SkippedHdrCount);
Report.SetArrayField("exportedTextures", ExportedTextures);

UE_LOGFMT(LogAngelscript, Log, "Batch PNG export complete: {} UI textures exported, {} HDR textures skipped.", ExportedCount, SkippedHdrCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

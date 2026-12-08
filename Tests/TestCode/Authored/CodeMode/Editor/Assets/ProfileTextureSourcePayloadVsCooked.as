/**
 * @version v1
 * @summary Compares FTextureSource uncompressed source bulk-data bytes against runtime GPU mip footprints to catch bloated high-bit-depth source textures wasting repository storage.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BulkData
 *
 * profile-texture-source-payload-vs-cooked
 */
/**
 * @begin profile-texture-source-payload-vs-cooked
 * @summary Inspects UTexture2D::Source bulk payload sizes against CalcTextureMemorySizeEnum to flag textures whose raw source payload is over 16x larger than cooked VRAM.
 * @topic CodeMode
 */
const float64 MaxSourceToRuntimeRatio = 16.0;
const int64 MinSourceAuditBytes = 4 * 1024 * 1024;

TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Texture2D")), TextureAssets);

FJsonArray BloatedTextures;
int64 TotalSourceBytes = 0;
int64 TotalRuntimeBytes = 0;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Tex = cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Tex == nullptr || !Tex.Source.IsValid())
	{
		continue;
	}
	AuditedCount += 1;

	int64 SourceBytes = Tex.Source.CalcMipSize(0) * Tex.Source.GetNumSlices();
	int64 RuntimeBytes = Tex.CalcTextureMemorySizeEnum(ETextureMipCount::TMC_AllMipsBiased);
	TotalSourceBytes += SourceBytes;
	TotalRuntimeBytes += RuntimeBytes;

	if (SourceBytes < MinSourceAuditBytes || RuntimeBytes <= 0)
	{
		continue;
	}

	float64 Ratio = float64(SourceBytes) / float64(RuntimeBytes);
	if (Ratio > MaxSourceToRuntimeRatio)
	{
		FJsonObject Item;
		Item.SetStringField("texturePath", Tex.GetPathName());
		Item.SetNumberField("sourceWidth", Tex.Source.GetSizeX());
		Item.SetNumberField("sourceHeight", Tex.Source.GetSizeY());
		Item.SetStringField("sourceFormat", FString::Format("{}", Tex.Source.GetFormat()));
		Item.SetNumberField("sourceMB", float64(SourceBytes) / (1024.0 * 1024.0));
		Item.SetNumberField("runtimeVramMB", float64(RuntimeBytes) / (1024.0 * 1024.0));
		Item.SetNumberField("sourceToRuntimeRatio", Ratio);
		BloatedTextures.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedTextures", AuditedCount);
Report.SetNumberField("totalSourceMB", float64(TotalSourceBytes) / (1024.0 * 1024.0));
Report.SetNumberField("totalRuntimeVramMB", float64(TotalRuntimeBytes) / (1024.0 * 1024.0));
Report.SetNumberField("bloatedTextureCount", BloatedTextures.Num());
Report.SetArrayField("bloatedTextures", BloatedTextures);

if (BloatedTextures.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Texture source audit flagged {} textures whose raw source bulk data exceeds {}x cooked VRAM.", BloatedTextures.Num(), MaxSourceToRuntimeRatio);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} textures maintain balanced source-to-cooked payload ratios.", AuditedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

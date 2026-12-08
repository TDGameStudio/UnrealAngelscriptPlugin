/**
 * @version v1
 * @summary Audits FTextureSource bit depth and source resolution against cooked MaxTextureSize to flag oversized 16-bit or 8K source art bloating repository storage.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * inspect-texture-source-art-bloat-and-bit-depth
 */
/**
 * @begin inspect-texture-source-art-bloat-and-bit-depth
 * @summary Compares FTextureSource raw dimensions and pixel format (TSF_RGBA16/TSF_RGBA16F) against cooked MaxTextureSize to flag repository bloat.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props"), TextureAssets, true);

FJsonArray BloatedSources;
int32 AuditedCount = 0;
int64 TotalWastedSourceBytes = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	FTextureSourceMetadata Meta = TextureAudit::GetSourceMetadata(Texture);
	int32 SourceMaxDim = FMath::Max(Meta.SourceWidth, Meta.SourceHeight);
	int32 EffectiveCookMax = Texture.MaxTextureSize > 0 ? Texture.MaxTextureSize : SourceMaxDim;

	bool bExcessiveDownscale = Texture.MaxTextureSize > 0 && SourceMaxDim >= Texture.MaxTextureSize * 4;
	bool bUnneededHighBitDepth = (Meta.SourceFormat == ETextureSourceFormat::TSF_RGBA16 || Meta.SourceFormat == ETextureSourceFormat::TSF_RGBA16F)
		&& Texture.CompressionSettings == TextureCompressionSettings::TC_Default;

	if (bExcessiveDownscale || bUnneededHighBitDepth)
	{
		TotalWastedSourceBytes += Meta.RawSourceBytes;
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("sourceWidth", Meta.SourceWidth);
		Entry.SetNumberField("sourceHeight", Meta.SourceHeight);
		Entry.SetNumberField("cookedMaxTextureSize", EffectiveCookMax);
		Entry.SetStringField("sourceFormat", FString::Format("{}", Meta.SourceFormat));
		Entry.SetNumberField("rawSourceMB", float64(Meta.RawSourceBytes) / (1024.0 * 1024.0));
		Entry.SetBoolField("excessiveDownscale", bExcessiveDownscale);
		Entry.SetBoolField("unneededHighBitDepth", bUnneededHighBitDepth);
		BloatedSources.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedTextures", AuditedCount);
Report.SetNumberField("bloatedSourceCount", BloatedSources.Num());
Report.SetNumberField("flaggedRawSourceMB", float64(TotalWastedSourceBytes) / (1024.0 * 1024.0));
Report.SetArrayField("bloatedSources", BloatedSources);

UE_LOGFMT(LogAngelscript, Log, "Flagged {} prop textures with oversized source art or unnecessary 16-bit formats.", BloatedSources.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

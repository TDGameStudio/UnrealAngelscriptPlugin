/**
 * @version v1
 * @summary Scans RGB source pixels via FTextureSource::LockMipReadOnly to detect monochrome textures that can switch to TC_Grayscale for 50% VRAM savings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * detect-monochrome-rgb-textures-for-grayscale
 */
/**
 * @begin detect-monochrome-rgb-textures-for-grayscale
 * @summary Analyzes per-pixel RGB channel divergence on TC_Default and TC_Masks textures to find grayscale candidates eligible for BC4 compression.
 * @topic CodeMode
 */
float32 MonochromeCoverageThreshold = 0.995f;
int32 MaxChannelDelta = 2;

TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props"), TextureAssets, true);

FJsonArray GrayscaleCandidates;
int32 InspectedCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	if (Texture.CompressionSettings == TextureCompressionSettings::TC_Grayscale
		|| Texture.CompressionSettings == TextureCompressionSettings::TC_Alpha
		|| Texture.CompressionSettings == TextureCompressionSettings::TC_Normalmap)
	{
		continue;
	}

	InspectedCount += 1;
	FTextureChannelStats Stats = TextureAudit::AnalyzeSourceChannels(Texture);
	if (Stats.MonochromePixelRatio >= MonochromeCoverageThreshold && Stats.MaxRgbChannelSpread <= MaxChannelDelta)
	{
		int64 CurrentBytes = TextureAudit::CalcVRAMBytes(Texture, ETextureMipCount::TMC_AllMips);
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("monochromePixelRatio", Stats.MonochromePixelRatio);
		Entry.SetNumberField("maxRgbSpread", Stats.MaxRgbChannelSpread);
		Entry.SetStringField("currentCompression", FString::Format("{}", Texture.CompressionSettings));
		Entry.SetNumberField("currentVramMB", float64(CurrentBytes) / (1024.0 * 1024.0));
		GrayscaleCandidates.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedTextures", InspectedCount);
Report.SetNumberField("grayscaleCandidateCount", GrayscaleCandidates.Num());
Report.SetArrayField("candidates", GrayscaleCandidates);

UE_LOGFMT(LogAngelscript, Log, "Identified {} monochrome RGB textures out of {} eligible for TC_Grayscale.", GrayscaleCandidates.Num(), InspectedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

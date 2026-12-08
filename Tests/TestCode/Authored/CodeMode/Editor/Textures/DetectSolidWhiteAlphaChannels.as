/**
 * @version v1
 * @summary Inspects source mip pixels via FTextureSource::LockMipReadOnly to detect solid-white alpha channels wasting VRAM and enables CompressionNoAlpha.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * detect-solid-white-alpha-channels
 */
/**
 * @begin detect-solid-white-alpha-channels
 * @summary Locks mip 0 pixels on RGBA Texture2D assets where CompressionNoAlpha is false, finds 100% opaque alpha channels, and estimates BC3-to-BC1 savings.
 * @topic CodeMode
 */
bool bAutoFixCompressionNoAlpha = false;
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), TextureAssets, true);

FJsonArray OpaqueAlphaOffenders;
int32 InspectedCount = 0;
int64 EstimatedSavingsBytes = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr || Texture.CompressionNoAlpha)
	{
		continue;
	}

	if (Texture.CompressionSettings != TextureCompressionSettings::TC_Default)
	{
		continue;
	}

	InspectedCount += 1;
	FTextureChannelStats Stats = TextureAudit::AnalyzeSourceChannels(Texture);
	if (!Stats.bHasAlphaChannel)
	{
		continue;
	}

	if (Stats.MinAlpha >= 254)
	{
		int64 CurrentBytes = TextureAudit::CalcVRAMBytes(Texture, ETextureMipCount::TMC_AllMips);
		int64 Savings = CurrentBytes / 2;
		EstimatedSavingsBytes += Savings;

		if (bAutoFixCompressionNoAlpha)
		{
			Texture.Modify();
			Texture.CompressionNoAlpha = true;
			Texture.PostEditChange();
		}

		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("width", Texture.GetSizeX());
		Entry.SetNumberField("height", Texture.GetSizeY());
		Entry.SetNumberField("minAlpha", Stats.MinAlpha);
		Entry.SetNumberField("estimatedVramSavingsMB", float64(Savings) / (1024.0 * 1024.0));
		OpaqueAlphaOffenders.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetBoolField("autoFixApplied", bAutoFixCompressionNoAlpha);
Report.SetNumberField("inspectedTextures", InspectedCount);
Report.SetNumberField("solidWhiteAlphaCount", OpaqueAlphaOffenders.Num());
Report.SetNumberField("estimatedTotalSavingsMB", float64(EstimatedSavingsBytes) / (1024.0 * 1024.0));
Report.SetArrayField("offenders", OpaqueAlphaOffenders);

UE_LOGFMT(LogAngelscript, Log, "Found {} textures with solid-white alpha channels; enabling CompressionNoAlpha saves {} MB.", OpaqueAlphaOffenders.Num(), float64(EstimatedSavingsBytes) / (1024.0 * 1024.0));
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

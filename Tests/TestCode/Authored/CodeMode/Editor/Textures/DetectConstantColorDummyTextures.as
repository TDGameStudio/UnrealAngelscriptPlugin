/**
 * @version v1
 * @summary Detects high-resolution textures filled with a single uniform color via FTextureSource::LockMipReadOnly that should be replaced by material parameters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * detect-constant-color-dummy-textures
 */
/**
 * @begin detect-constant-color-dummy-textures
 * @summary Locks mip 0 on Texture2D assets >= 256px and flags uniform single-color textures wasting texture samplers and VRAM.
 * @topic CodeMode
 */
int32 MinDimensionToAudit = 256;
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"Texture2D"), TextureAssets);

FJsonArray ConstantTextures;
int32 InspectedCount = 0;
int64 WastedVramBytes = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FString PackageStr = f"{TextureAssets[Index].PackageName}";
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	if (Texture.GetSizeX() < MinDimensionToAudit && Texture.GetSizeY() < MinDimensionToAudit)
	{
		continue;
	}

	InspectedCount += 1;
	FTextureChannelStats Stats = TextureAudit::AnalyzeSourceChannels(Texture);
	bool bUniformColor = (Stats.MaxR - Stats.MinR) <= 1
		&& (Stats.MaxG - Stats.MinG) <= 1
		&& (Stats.MaxB - Stats.MinB) <= 1
		&& (!Stats.bHasAlphaChannel || (Stats.MaxAlpha - Stats.MinAlpha) <= 1);

	if (bUniformColor)
	{
		int64 MemBytes = TextureAudit::CalcVRAMBytes(Texture, ETextureMipCount::TMC_AllMips);
		WastedVramBytes += MemBytes;

		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("width", Texture.GetSizeX());
		Entry.SetNumberField("height", Texture.GetSizeY());
		Entry.SetNumberField("uniformR", Stats.MinR);
		Entry.SetNumberField("uniformG", Stats.MinG);
		Entry.SetNumberField("uniformB", Stats.MinB);
		Entry.SetNumberField("wastedVramMB", float64(MemBytes) / (1024.0 * 1024.0));
		ConstantTextures.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedTextures", InspectedCount);
Report.SetNumberField("constantColorCount", ConstantTextures.Num());
Report.SetNumberField("wastedVramMB", float64(WastedVramBytes) / (1024.0 * 1024.0));
Report.SetArrayField("constantTextures", ConstantTextures);

if (ConstantTextures.Num() > 0)
{
	Warning(f"Found {ConstantTextures.Num()} high-res uniform single-color textures wasting {float64(WastedVramBytes) / (1024.0 * 1024.0)} MB.");
}
else
{
	Log(f"No uniform single-color textures found among {InspectedCount} inspected assets.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

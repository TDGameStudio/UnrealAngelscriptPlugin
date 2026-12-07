/**
 * @version v1
 * @summary Audits console Texture2D compression formats for BC7, BC5, and BC1 efficiency, detecting wasteful RGBA8 or BC7 usage on opaque low-frequency masks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-console-bc7-and-bcn-texture-format-check
 */
/**
 * @begin check-console-bc7-and-bcn-texture-format-check
 * @summary Evaluates /Game/Environment Texture2D assets for BC7 overuse on constant-alpha textures, non-BC5 normal maps, and 4K textures lacking virtual texturing.
 * @topic CodeMode
 */
TArray<FAssetData> EnvTextures;
IAssetRegistry::GetAssetsByPath(n"/Game/Environment", EnvTextures, true);

int32 TexturesChecked = 0;
int32 WastefulBc7Count = 0;
int32 BadNormalFormatCount = 0;
int32 LargeNonVtCount = 0;
int64 PotentialVramSavingsBytes = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < EnvTextures.Num(); ++Index)
{
	FAssetData Asset = EnvTextures[Index];
	if (Asset.AssetClassPath.AssetName != n"Texture2D")
	{
		continue;
	}

	UTexture2D Tex = Cast<UTexture2D>(Asset.GetAsset());
	if (Tex == nullptr)
	{
		continue;
	}

	TexturesChecked += 1;
	int32 Width = Tex.Blueprint_GetSizeX();
	int32 Height = Tex.Blueprint_GetSizeY();
	FString CompSettings;
	FString VtStreaming;
	CodeMode::Reflection::GetPropertyText(Tex, "CompressionSettings", CompSettings);
	CodeMode::Reflection::GetPropertyText(Tex, "VirtualTextureStreaming", VtStreaming);

	bool bAlphaAllWhite = false;
	bool bIsMonochrome = false;
	TextureAudit::AnalyzeSourceChannels(Tex, bAlphaAllWhite, bIsMonochrome);

	FString AssetName = f"{Asset.AssetName}";
	bool bLooksLikeNormal = AssetName.EndsWith("_N") || AssetName.Contains("_Normal");
	bool bBadNormal = bLooksLikeNormal && !CompSettings.Contains("Normalmap");
	bool bWastefulBc7 = CompSettings.Contains("BC7") && bAlphaAllWhite && bIsMonochrome;
	bool bLargeNonVt = (Width >= 4096 || Height >= 4096) && VtStreaming != "True";

	if (bBadNormal)
	{
		BadNormalFormatCount += 1;
	}
	if (bWastefulBc7)
	{
		WastefulBc7Count += 1;
		int64 Bc7Bytes = TextureAudit::CalcVRAMBytes(Tex, "BC7");
		int64 Bc4Bytes = TextureAudit::CalcVRAMBytes(Tex, "BC4");
		if (Bc7Bytes > Bc4Bytes)
		{
			PotentialVramSavingsBytes += (Bc7Bytes - Bc4Bytes);
		}
	}
	if (bLargeNonVt)
	{
		LargeNonVtCount += 1;
	}

	if (bBadNormal || bWastefulBc7 || bLargeNonVt)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", f"{Asset.PackageName}");
		Hit.SetNumberField("width", Width);
		Hit.SetNumberField("height", Height);
		Hit.SetStringField("compressionSettings", CompSettings);
		Hit.SetBoolField("wastefulBc7OnMonochrome", bWastefulBc7);
		Hit.SetBoolField("nonBc5NormalMap", bBadNormal);
		Hit.SetBoolField("fourKWithoutVirtualTexture", bLargeNonVt);
		Findings.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("texturesChecked", TexturesChecked);
Report.SetNumberField("wastefulBc7Count", WastefulBc7Count);
Report.SetNumberField("badNormalFormatCount", BadNormalFormatCount);
Report.SetNumberField("fourKNonVtCount", LargeNonVtCount);
Report.SetNumberField("potentialVramSavingsMB", float64(PotentialVramSavingsBytes) / (1024.0 * 1024.0));
Report.SetArrayField("findings", Findings);

if (Findings.Num() > 0)
{
	Warning(f"Console BCn audit flagged {Findings.Num()} textures ({WastefulBc7Count} wasteful BC7, {BadNormalFormatCount} non-BC5 normals, {LargeNonVtCount} 4K non-VT).");
}
else
{
	Log(f"Console BCn texture audit passed across {TexturesChecked} textures.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

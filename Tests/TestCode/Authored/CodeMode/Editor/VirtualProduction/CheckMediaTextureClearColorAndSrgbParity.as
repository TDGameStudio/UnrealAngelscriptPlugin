/**
 * @version v1
 * @summary Audits UMediaTexture assets for AutoClear, mipmap generation, and SRGB settings matching linear EXR versus video inputs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MediaTakeRecorder
 * @topic Cap:TexturePixelInspect
 *
 * check-media-texture-clear-color-and-srgb-parity
 */
/**
 * @begin check-media-texture-clear-color-and-srgb-parity
 * @summary Inspects project UMediaTexture assets to verify AutoClear is enabled, mipmaps are configured, and SRGB matches linear vs sRGB naming conventions.
 * @topic CodeMode
 */
TArray<FAssetData> MediaTexAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/MediaAssets"), FName("MediaTexture")), MediaTexAssets);

FJsonArray TextureFindings;
int32 InspectedTextures = 0;

for (int32 Index = 0; Index < MediaTexAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", MediaTexAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject MediaTex = MediaTexAssets[Index].GetAsset();
	if (MediaTex == nullptr)
	{
		continue;
	}

	InspectedTextures += 1;
	bool bAutoClear = MediaAudit::IsMediaTextureAutoClear(MediaTex);
	bool bGenMips = MediaAudit::IsMediaTextureGenMipsEnabled(MediaTex);
	int32 NumMips = MediaAudit::GetMediaTextureNumMips(MediaTex);
	bool bSrgb = MediaAudit::IsMediaTextureSrgb(MediaTex);
	bool bIsLinearExr = PackageStr.Contains("EXR") || PackageStr.Contains("Linear") || PackageStr.Contains("ACES");
	bool bSrgbMismatch = (bIsLinearExr && bSrgb);

	if (!bAutoClear || (bGenMips && NumMips <= 1) || bSrgbMismatch)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", MediaTex.GetPathName());
		Entry.SetBoolField("autoClear", bAutoClear);
		Entry.SetBoolField("enableGenMips", bGenMips);
		Entry.SetNumberField("numMips", NumMips);
		Entry.SetBoolField("srgb", bSrgb);
		Entry.SetBoolField("linearExrSrgbMismatch", bSrgbMismatch);
		TextureFindings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedMediaTextures", InspectedTextures);
Report.SetNumberField("findingCount", TextureFindings.Num());
Report.SetArrayField("textureFindings", TextureFindings);

if (TextureFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "MediaTexture audit flagged {} textures with AutoClear, mipmap, or linear/SRGB mismatches.", TextureFindings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} UMediaTexture assets with consistent AutoClear, mipmap, and SRGB settings.", InspectedTextures);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

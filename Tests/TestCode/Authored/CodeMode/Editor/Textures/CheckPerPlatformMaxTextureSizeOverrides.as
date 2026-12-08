/**
 * @version v1
 * @summary Audits UTexture MaxTextureSize and PerPlatformMaxTextureSize overrides to ensure 4K/8K textures carry proper mobile and console caps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-per-platform-max-texture-size-overrides
 */
/**
 * @begin check-per-platform-max-texture-size-overrides
 * @summary Inspects FPerPlatformInt MaxTextureSize overrides for Android and Switch on high-resolution Texture2D assets and flags uncapped assets.
 * @topic CodeMode
 */
int32 MobileMaxAllowed = 1024;
int32 ConsoleHandheldMaxAllowed = 2048;

TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Texture2D")), TextureAssets);

FJsonArray UncappedTextures;
int32 HighResCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", TextureAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	int32 ImportedMax = FMath::Max(Texture.GetSizeX(), Texture.GetSizeY());
	if (ImportedMax < 4096)
	{
		continue;
	}

	HighResCount += 1;
	int32 AndroidCap = TextureAudit::GetPerPlatformMaxTextureSize(Texture, FName("Android"));
	int32 SwitchCap = TextureAudit::GetPerPlatformMaxTextureSize(Texture, FName("Switch"));

	bool bAndroidUncapped = AndroidCap == 0 || AndroidCap > MobileMaxAllowed;
	bool bSwitchUncapped = SwitchCap == 0 || SwitchCap > ConsoleHandheldMaxAllowed;

	if (bAndroidUncapped || bSwitchUncapped)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("importedMaxDim", ImportedMax);
		Entry.SetNumberField("defaultMaxTextureSize", Texture.MaxTextureSize);
		Entry.SetNumberField("androidCap", AndroidCap);
		Entry.SetNumberField("switchCap", SwitchCap);
		UncappedTextures.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("highResTexturesAudited", HighResCount);
Report.SetNumberField("uncappedCount", UncappedTextures.Num());
Report.SetArrayField("uncappedTextures", UncappedTextures);

if (UncappedTextures.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} 4K+ textures missing mobile or handheld PerPlatformMaxTextureSize caps.", UncappedTextures.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} 4K+ textures have valid per-platform size caps.", HighResCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

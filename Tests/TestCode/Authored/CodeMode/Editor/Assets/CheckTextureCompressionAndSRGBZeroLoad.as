/**
 * @version v1
 * @summary Audits normal map and ORM mask Texture2D AssetRegistry tags to catch linear textures mistakenly saved with sRGB enabled or wrong compression settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-texture-compression-and-srgb-zero-load
 */
/**
 * @begin check-texture-compression-and-srgb-zero-load
 * @summary Inspects SRGB and CompressionSettings tags on _N and _ORM textures under /Game/ without loading texture assets and reports color-space or compression mismatches.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Texture2D")), TextureAssets);

int32 NormalMapsChecked = 0;
int32 MaskMapsChecked = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FAssetData Asset = TextureAssets[Index];
	FString PkgPath = FString::Format("{}", Asset.PackageName);
	if (!PkgPath.StartsWith("/Game/"))
	{
		continue;
	}

	FString AssetName = FString::Format("{}", Asset.AssetName);
	bool bIsNormal = AssetName.EndsWith("_N") || AssetName.EndsWith("_Normal");
	bool bIsMask = AssetName.EndsWith("_ORM") || AssetName.EndsWith("_MRA") || AssetName.EndsWith("_Mask");
	if (!bIsNormal && !bIsMask)
	{
		continue;
	}

	FString SrgbTag;
	FString CompressionTag;
	IAssetRegistry::GetAssetTagValue(Asset, FName("SRGB"), SrgbTag);
	IAssetRegistry::GetAssetTagValue(Asset, FName("CompressionSettings"), CompressionTag);

	bool bSrgbEnabled = SrgbTag == "True" || SrgbTag == "true" || SrgbTag == "1";

	if (bIsNormal)
	{
		NormalMapsChecked += 1;
		bool bValidNormalCompression = CompressionTag.Contains("Normalmap");
		if (bSrgbEnabled || !bValidNormalCompression)
		{
			FJsonObject Issue;
			Issue.SetStringField("packageName", PkgPath);
			Issue.SetStringField("textureRole", "NormalMap");
			Issue.SetBoolField("srgbEnabled", bSrgbEnabled);
			Issue.SetStringField("compressionSettings", CompressionTag);
			Violations.AddObject(Issue);
		}
	}
	else if (bIsMask)
	{
		MaskMapsChecked += 1;
		bool bValidMaskCompression = CompressionTag.Contains("Masks");
		if (bSrgbEnabled || !bValidMaskCompression)
		{
			FJsonObject Issue;
			Issue.SetStringField("packageName", PkgPath);
			Issue.SetStringField("textureRole", "LinearMask");
			Issue.SetBoolField("srgbEnabled", bSrgbEnabled);
			Issue.SetStringField("compressionSettings", CompressionTag);
			Violations.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("normalMapsChecked", NormalMapsChecked);
Report.SetNumberField("maskMapsChecked", MaskMapsChecked);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} normal/mask textures with incorrect sRGB or compression settings.", Violations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} normal maps and {} mask textures have valid linear compression settings.", NormalMapsChecked, MaskMapsChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

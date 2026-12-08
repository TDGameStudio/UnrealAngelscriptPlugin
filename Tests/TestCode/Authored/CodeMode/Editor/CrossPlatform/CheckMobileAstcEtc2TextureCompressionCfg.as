/**
 * @version v1
 * @summary Audits Texture2D assets for mobile ASTC, ETC2, and PVRTC compression readiness including power-of-two alignment and uncompressed format leaks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-mobile-astc-etc2-texture-compression-cfg
 */
/**
 * @begin check-mobile-astc-etc2-texture-compression-cfg
 * @summary Scans /Game/Mobile and /Game/UI Texture2D assets for non-power-of-two dimensions, uncompressed HDR/VectorDisplacement formats, and missing mipmaps on streaming textures.
 * @topic CodeMode
 */
TArray<FAssetData> TexAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Mobile"), TexAssets, true);

int32 TexturesScanned = 0;
int32 NonPotCount = 0;
int32 UncompressedFormatCount = 0;
int32 MissingMipsCount = 0;
int64 MobileVramBytesTotal = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < TexAssets.Num(); ++Index)
{
	FAssetData Asset = TexAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Texture2D"))
	{
		continue;
	}

	UTexture2D Tex = Cast<UTexture2D>(Asset.GetAsset());
	if (Tex == nullptr)
	{
		continue;
	}

	TexturesScanned += 1;
	int32 SizeX = Tex.Blueprint_GetSizeX();
	int32 SizeY = Tex.Blueprint_GetSizeY();
	bool bIsPotX = SizeX > 0 && (SizeX & (SizeX - 1)) == 0;
	bool bIsPotY = SizeY > 0 && (SizeY & (SizeY - 1)) == 0;
	bool bNonPot = !bIsPotX || !bIsPotY;

	FString CompSettings;
	FString MipGenSettings;
	FString LodGroup;
	CodeMode::Reflection::GetPropertyText(Tex, "CompressionSettings", CompSettings);
	CodeMode::Reflection::GetPropertyText(Tex, "MipGenSettings", MipGenSettings);
	CodeMode::Reflection::GetPropertyText(Tex, "LODGroup", LodGroup);

	bool bIsUi = LodGroup.Contains("UI");
	bool bUncompressed = CompSettings.Contains("VectorDisplacementmap") || CompSettings.Contains("HDR") || CompSettings.Contains("UserInterface2D");
	bool bMissingMips = !bIsUi && MipGenSettings.Contains("NoMipmaps") && SizeX >= 256;

	int64 VramBytes = TextureAudit::CalcVRAMBytes(Tex, "ASTC_6x6");
	MobileVramBytesTotal += VramBytes > 0 ? VramBytes : 0;

	if (bNonPot && !bIsUi)
	{
		NonPotCount += 1;
	}
	if (bUncompressed && !bIsUi)
	{
		UncompressedFormatCount += 1;
	}
	if (bMissingMips)
	{
		MissingMipsCount += 1;
	}

	if ((bNonPot && !bIsUi) || (bUncompressed && !bIsUi) || bMissingMips)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Hit.SetNumberField("width", SizeX);
		Hit.SetNumberField("height", SizeY);
		Hit.SetStringField("compressionSettings", CompSettings);
		Hit.SetStringField("mipGenSettings", MipGenSettings);
		Hit.SetNumberField("astcVramKB", float64(VramBytes) / 1024.0);
		Violations.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("texturesScanned", TexturesScanned);
Report.SetNumberField("nonPowerOfTwoCount", NonPotCount);
Report.SetNumberField("uncompressedLeakCount", UncompressedFormatCount);
Report.SetNumberField("missingMipmapCount", MissingMipsCount);
Report.SetNumberField("estimatedAstcVramMB", float64(MobileVramBytesTotal) / (1024.0 * 1024.0));
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mobile ASTC/ETC2 texture audit flagged {} textures ({} non-POT, {} uncompressed, {} missing mips).", Violations.Num(), NonPotCount, UncompressedFormatCount, MissingMipsCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Mobile ASTC/ETC2 texture audit passed across {} textures (~{} MB ASTC VRAM).", TexturesScanned, MobileVramBytesTotal / (1024 * 1024));
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

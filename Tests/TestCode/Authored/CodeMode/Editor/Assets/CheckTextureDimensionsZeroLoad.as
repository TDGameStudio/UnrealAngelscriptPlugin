/**
 * @version v1
 * @summary Performs a zero-load AssetRegistry audit of Texture2D dimensions to detect oversized textures above 2048px and non-power-of-two resolutions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-texture-dimensions-zero-load
 */
/**
 * @begin check-texture-dimensions-zero-load
 * @summary Parses the Dimensions and LODGroup AssetRegistry tags on /Game/ Texture2D assets without loading pixel buffers to flag oversized and non-POT textures.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Texture2D")), TextureAssets);

const int32 MaxAllowedDimension = 2048;
int32 GameTexturesScanned = 0;
FJsonArray OversizedTextures;
FJsonArray NonPowerOfTwoTextures;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FAssetData Asset = TextureAssets[Index];
	FString PkgPath = FString::Format("{}", Asset.PackageName);
	if (!PkgPath.StartsWith("/Game/"))
	{
		continue;
	}

	GameTexturesScanned += 1;

	FString DimStr;
	if (!IAssetRegistry::GetAssetTagValue(Asset, FName("Dimensions"), DimStr))
	{
		continue;
	}

	int32 XPos = DimStr.Find("x");
	if (XPos <= 0)
	{
		continue;
	}

	int32 Width = String::Conv_StringToInt(DimStr.Left(XPos));
	int32 Height = String::Conv_StringToInt(DimStr.RightChop(XPos + 1));
	if (Width <= 0 || Height <= 0)
	{
		continue;
	}

	FString LodGroup;
	IAssetRegistry::GetAssetTagValue(Asset, FName("LODGroup"), LodGroup);

	bool bWidthPot = (Width & (Width - 1)) == 0;
	bool bHeightPot = (Height & (Height - 1)) == 0;

	if (Width > MaxAllowedDimension || Height > MaxAllowedDimension)
	{
		FJsonObject OverObj;
		OverObj.SetStringField("packageName", PkgPath);
		OverObj.SetNumberField("width", Width);
		OverObj.SetNumberField("height", Height);
		OverObj.SetStringField("lodGroup", LodGroup);
		OversizedTextures.AddObject(OverObj);
	}

	if ((!bWidthPot || !bHeightPot) && !LodGroup.Contains("UI"))
	{
		FJsonObject NonPotObj;
		NonPotObj.SetStringField("packageName", PkgPath);
		NonPotObj.SetNumberField("width", Width);
		NonPotObj.SetNumberField("height", Height);
		NonPotObj.SetStringField("lodGroup", LodGroup);
		NonPowerOfTwoTextures.AddObject(NonPotObj);
	}
}

FJsonObject Report;
Report.SetNumberField("gameTexturesScanned", GameTexturesScanned);
Report.SetNumberField("maxAllowedDimension", MaxAllowedDimension);
Report.SetNumberField("oversizedCount", OversizedTextures.Num());
Report.SetNumberField("nonPowerOfTwoCount", NonPowerOfTwoTextures.Num());
Report.SetArrayField("oversizedTextures", OversizedTextures);
Report.SetArrayField("nonPowerOfTwoTextures", NonPowerOfTwoTextures);

if (OversizedTextures.Num() > 0 || NonPowerOfTwoTextures.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Texture dimension audit flagged {} oversized and {} non-POT textures.", OversizedTextures.Num(), NonPowerOfTwoTextures.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} /Game/ textures meet dimension and power-of-two standards.", GameTexturesScanned);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

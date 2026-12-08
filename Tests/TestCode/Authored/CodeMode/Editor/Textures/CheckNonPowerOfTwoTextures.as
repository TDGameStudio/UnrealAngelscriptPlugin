/**
 * @version v1
 * @summary Detects non-power-of-two Texture2D assets outside UI folders that break mipmap chain generation and GPU block compression.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-non-power-of-two-textures
 */
/**
 * @begin check-non-power-of-two-textures
 * @summary Checks imported dimensions of non-UI UTexture2D assets with bitwise power-of-two tests and reports NPOT textures.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Texture2D")), TextureAssets);

FJsonArray NpotTextures;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", TextureAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/") || PackageStr.StartsWith("/Game/UI/") || PackageStr.StartsWith("/Game/HUD/"))
	{
		continue;
	}

	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	int32 Width = Texture.GetSizeX();
	int32 Height = Texture.GetSizeY();
	bool bWidthPot = Width > 0 && (Width & (Width - 1)) == 0;
	bool bHeightPot = Height > 0 && (Height & (Height - 1)) == 0;

	if (!bWidthPot || !bHeightPot)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetNumberField("width", Width);
		Entry.SetNumberField("height", Height);
		Entry.SetStringField("powerOfTwoMode", FString::Format("{}", Texture.PowerOfTwoMode));
		Entry.SetStringField("lodGroup", FString::Format("{}", Texture.LODGroup));
		NpotTextures.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedNonUiTextures", AuditedCount);
Report.SetNumberField("npotViolationCount", NpotTextures.Num());
Report.SetArrayField("npotTextures", NpotTextures);

if (NpotTextures.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} non-power-of-two world textures that disable streaming mip chains.", NpotTextures.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} non-UI textures use power-of-two dimensions.", AuditedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

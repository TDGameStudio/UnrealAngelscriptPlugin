/**
 * @version v1
 * @summary Identify unreferenced Texture2D assets across the project while excluding developer sandboxes and UI icon atlases.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-unused-textures-in-content-tree
 */
/**
 * @begin check-unused-textures-in-content-tree
 * @summary Query Texture2D assets via GetAssetsByClass and report unused textures outside exempt folders.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath("/Script/Engine.Texture2D"), TextureAssets, false);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray UnusedTextures;
int32 SkippedExemptCount = 0;
int32 ActiveTextureCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FAssetData Asset = TextureAssets[Index];
	FString PkgPath = FString::Format("{}", Asset.PackagePath);

	if (!PkgPath.StartsWith("/Game/"))
	{
		continue;
	}
	if (PkgPath.StartsWith("/Game/Developers") || PkgPath.StartsWith("/Game/UI/Icons"))
	{
		SkippedExemptCount += 1;
		continue;
	}

	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Referencers);
	if (Referencers.Num() == 0)
	{
		UnusedTextures.AddString(Asset.GetObjectPathString());
	}
	else
	{
		ActiveTextureCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalProjectTextures", ActiveTextureCount + UnusedTextures.Num());
Report.SetNumberField("skippedExemptTextures", SkippedExemptCount);
Report.SetNumberField("unusedTextureCount", UnusedTextures.Num());
Report.SetArrayField("unusedTextures", UnusedTextures);

if (UnusedTextures.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} unreferenced Texture2D assets in /Game.", UnusedTextures.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Texture usage audit complete: {} active, {} unused.", ActiveTextureCount, UnusedTextures.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

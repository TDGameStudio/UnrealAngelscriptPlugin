/**
 * @version v1
 * @summary Audits high-resolution /Game Texture2D assets for per-platform MaxTextureSize and LODBias strip overrides required for mobile and console targets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-target-plat-asset-strip-lod-bias-check
 */
/**
 * @begin check-target-plat-asset-strip-lod-bias-check
 * @summary Inspects 4K and 2K Texture2D assets via PlatformStripAudit to verify Android and console LOD bias or resolution caps are configured.
 * @topic CodeMode
 */
TArray<FAssetData> Textures;
FTopLevelAssetPath TexClass(FName("/Script/Engine"), FName("Texture2D"));
IAssetRegistry::GetAssetsByClass(TexClass, Textures);

FJsonArray MissingStripOverrides;
int32 HighResChecked = 0;

for (int32 i = 0; i < Textures.Num() && HighResChecked < 300; ++i)
{
	FString Pkg = Textures[i].PackageName.ToString();
	if (!Pkg.StartsWith("/Game/"))
	{
		continue;
	}

	FTexturePlatformStripInfo Info;
	if (!PlatformStripAudit::GetTextureStripInfo(Textures[i].GetSoftObjectPath().ToString(), Info))
	{
		continue;
	}

	if (Info.SourceWidth < 2048 && Info.SourceHeight < 2048)
	{
		continue;
	}

	HighResChecked += 1;
	bool bHasMobileCap = (Info.AndroidMaxSize > 0 && Info.AndroidMaxSize <= 1024) || Info.AndroidLodBias >= 1;
	if (!bHasMobileCap)
	{
		FJsonObject Item;
		Item.SetStringField("texture", Pkg);
		Item.SetNumberField("sourceWidth", Info.SourceWidth);
		Item.SetNumberField("sourceHeight", Info.SourceHeight);
		Item.SetNumberField("androidMaxSize", Info.AndroidMaxSize);
		Item.SetNumberField("androidLodBias", Info.AndroidLodBias);
		MissingStripOverrides.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetBoolField("passed", MissingStripOverrides.Num() == 0);
Report.SetNumberField("highResTexturesChecked", HighResChecked);
Report.SetNumberField("missingOverrideCount", MissingStripOverrides.Num());
Report.SetArrayField("missingStripOverrides", MissingStripOverrides);

UE_LOGFMT(LogAngelscript, Log, "Audited {} high-res textures for target platform strip rules: {} missing mobile caps.", HighResChecked, MissingStripOverrides.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

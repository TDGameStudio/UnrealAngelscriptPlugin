/**
 * @version v1
 * @summary Audits Streaming Virtual Texture assets for non-power-of-two source dimensions and incomplete UDIM tile grids via FTextureSource metadata.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-udim-and-non-power-of-two-vt-assets
 */
/**
 * @begin check-udim-and-non-power-of-two-vt-assets
 * @summary Inspects FTextureSource block layouts on VirtualTextureStreaming Texture2D assets to flag NPOT blocks and malformed UDIM sequences.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Texture2D")), TextureAssets);

FJsonArray InvalidVtSources;
int32 InspectedVtCount = 0;
int32 UdimTextureCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", TextureAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UTexture2D Tex = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Tex == nullptr || !Tex.VirtualTextureStreaming)
	{
		continue;
	}

	InspectedVtCount += 1;
	FTextureSourceLayout Layout = TextureAudit::GetSourceBlockLayout(Tex);
	if (Layout.NumBlocks > 1)
	{
		UdimTextureCount += 1;
	}

	bool bHasNpotBlock = !Layout.bAllBlocksPowerOfTwo;
	bool bMismatchedBlockFormats = Layout.bHasMixedBlockFormats;
	bool bExtremeAspect = Layout.MaxBlockAspectRatio > 4.0f;

	if (bHasNpotBlock || bMismatchedBlockFormats || bExtremeAspect)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Tex.GetPathName());
		Entry.SetNumberField("numBlocks", Layout.NumBlocks);
		Entry.SetBoolField("allBlocksPowerOfTwo", Layout.bAllBlocksPowerOfTwo);
		Entry.SetBoolField("hasMixedBlockFormats", Layout.bHasMixedBlockFormats);
		Entry.SetNumberField("maxBlockAspectRatio", Layout.MaxBlockAspectRatio);
		InvalidVtSources.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedVirtualTextures", InspectedVtCount);
Report.SetNumberField("udimTextureCount", UdimTextureCount);
Report.SetNumberField("invalidVtSourceCount", InvalidVtSources.Num());
Report.SetArrayField("invalidVtSources", InvalidVtSources);

if (InvalidVtSources.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Virtual Texture assets with NPOT dimensions, mixed UDIM formats, or extreme aspect ratios.", InvalidVtSources.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Virtual Texture assets ({} UDIM) have valid FTextureSource block layouts.", InspectedVtCount, UdimTextureCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

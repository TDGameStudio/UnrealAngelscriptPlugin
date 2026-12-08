/**
 * @version v1
 * @summary Detects UI textures referenced by FSlateBrush slots that use wrong compression, mipmaps, or LOD group settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:TexturePixelInspect
 * @topic Cap:ClangAutoBind
 *
 * detect-uncompressed-ui-textures-in-brushes
 */
/**
 * @begin detect-uncompressed-ui-textures-in-brushes
 * @summary Detects UI textures referenced by FSlateBrush slots that use wrong compression, mipmaps, or LOD group settings.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

TSet<FString> CheckedTextures;
FJsonArray NonCompliantTextures;
int32 BrushTextureRefs = 0;

for (int32 i = 0; i < WidgetAssets.Num(); ++i)
{
	if (WidgetAssets[i].AssetClassPath.GetAssetName() != FName("WidgetBlueprint"))
	{
		continue;
	}

	TArray<UWidget> Widgets;
	UMGAudit::GetWidgetTree(WidgetAssets[i].GetSoftObjectPath().ToString(), Widgets);

	for (int32 w = 0; w < Widgets.Num(); ++w)
	{
		UImage ImageWidget = Cast<UImage>(Widgets[w]);
		if (ImageWidget == nullptr)
		{
			continue;
		}

		UTexture2D Tex = Cast<UTexture2D>(ImageWidget.GetBrush().GetResourceObject());
		if (Tex == nullptr)
		{
			continue;
		}

		BrushTextureRefs++;
		FString TexPath = Tex.GetPathName();
		if (CheckedTextures.Contains(TexPath))
		{
			continue;
		}
		CheckedTextures.Add(TexPath);

		bool bWrongLODGroup = Tex.LODGroup != TextureGroup::TEXTUREGROUP_UI;
		bool bHasMips = Tex.MipGenSettings != TextureMipGenSettings::TMGS_NoMipmaps;
		bool bUncompressedHDR = Tex.CompressionSettings == TextureCompressionSettings::TC_HDR || Tex.CompressionSettings == TextureCompressionSettings::TC_VectorDisplacementmap;
		int64 VramBytes = TextureAudit::CalcVRAMBytes(Tex);

		if (bWrongLODGroup || bHasMips || bUncompressedHDR)
		{
			FJsonObject Entry;
			Entry.SetStringField("texture", TexPath);
			Entry.SetStringField("firstWidgetAsset", WidgetAssets[i].PackageName.ToString());
			Entry.SetBoolField("wrongLODGroup", bWrongLODGroup);
			Entry.SetBoolField("hasMipMaps", bHasMips);
			Entry.SetBoolField("heavyCompression", bUncompressedHDR);
			Entry.SetNumberField("vramKB", double(VramBytes) / 1024.0);
			NonCompliantTextures.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("brushTextureReferences", BrushTextureRefs);
Report.SetNumberField("uniqueTexturesAudited", CheckedTextures.Num());
Report.SetNumberField("nonCompliantCount", NonCompliantTextures.Num());
Report.SetArrayField("nonCompliantTextures", NonCompliantTextures);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Audited {} unique UI brush textures; found {} with invalid compression or mip settings.", CheckedTextures.Num(), NonCompliantTextures.Num());
/** @end */

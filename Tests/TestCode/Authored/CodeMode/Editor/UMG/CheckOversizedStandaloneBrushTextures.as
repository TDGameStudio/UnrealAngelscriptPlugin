/**
 * @version v1
 * @summary Identifies oversized standalone textures used directly in FSlateBrush widgets instead of packed UI atlases.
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
 * check-oversized-standalone-brush-textures
 */
/**
 * @begin check-oversized-standalone-brush-textures
 * @summary Identifies oversized standalone textures used directly in FSlateBrush widgets instead of packed UI atlases.
 * @topic CodeMode
 */
const int32 MaxStandaloneDim = 512;
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray OversizedBrushes;
int64 TotalOversizedVramBytes = 0;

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
		UImage Img = Cast<UImage>(Widgets[w]);
		if (Img == nullptr)
		{
			continue;
		}

		UObject Resource = Img.GetBrush().GetResourceObject();
		if (Resource == nullptr)
		{
			continue;
		}

		bool bIsAtlasInterface = Resource.ImplementsInterface(USlateTextureAtlasInterface::StaticClass());
		UTexture2D Tex = Cast<UTexture2D>(Resource);
		if (Tex == nullptr || bIsAtlasInterface)
		{
			continue;
		}

		int32 Width = Tex.GetSizeX();
		int32 Height = Tex.GetSizeY();
		if (Width > MaxStandaloneDim || Height > MaxStandaloneDim)
		{
			int64 Bytes = TextureAudit::CalcVRAMBytes(Tex);
			TotalOversizedVramBytes += Bytes;

			FJsonObject Item;
			Item.SetStringField("widgetBlueprint", WidgetAssets[i].PackageName.ToString());
			Item.SetStringField("widgetName", Img.GetName());
			Item.SetStringField("texturePath", Tex.GetPathName());
			Item.SetNumberField("width", Width);
			Item.SetNumberField("height", Height);
			Item.SetNumberField("vramKB", double(Bytes) / 1024.0);
			OversizedBrushes.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("maxAllowedDimension", MaxStandaloneDim);
Report.SetNumberField("oversizedBrushCount", OversizedBrushes.Num());
Report.SetNumberField("totalOversizedVramMB", double(TotalOversizedVramBytes) / (1024.0 * 1024.0));
Report.SetArrayField("oversizedBrushes", OversizedBrushes);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Found {} oversized standalone brush textures consuming {} MB VRAM.", OversizedBrushes.Num(), double(TotalOversizedVramBytes) / (1024.0 * 1024.0));
/** @end */

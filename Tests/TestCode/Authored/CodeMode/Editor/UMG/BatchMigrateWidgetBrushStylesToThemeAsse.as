/**
 * @version v1
 * @summary Batch replaces deprecated inline SlateBrush textures on UImage and UBorder widgets with standardized UI theme atlas textures.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * batch-migrate-widget-brush-styles-to-theme-assets
 */
/**
 * @begin batch-migrate-widget-brush-styles-to-theme-assets
 * @summary Remaps legacy UI brush texture references on UImage and UBorder widgets to approved theme textures and updates nine-slice margins.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

TMap<FString, FString> LegacyToThemeBrushMap;
LegacyToThemeBrushMap.Add("/Game/UI/Legacy/T_PanelFrame_Old.T_PanelFrame_Old", "/Game/UI/Theme/T_Theme_PanelFrame_9Slice.T_Theme_PanelFrame_9Slice");
LegacyToThemeBrushMap.Add("/Game/UI/Legacy/T_ButtonBg_Old.T_ButtonBg_Old", "/Game/UI/Theme/T_Theme_ButtonBg_9Slice.T_Theme_ButtonBg_9Slice");
LegacyToThemeBrushMap.Add("/Game/UI/Legacy/T_TooltipBg_Old.T_TooltipBg_Old", "/Game/UI/Theme/T_Theme_TooltipBg_9Slice.T_Theme_TooltipBg_9Slice");

int32 UpdatedBrushes = 0;
int32 ModifiedWidgetBPs = 0;
FJsonArray BrushMigrations;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("WidgetBlueprint"))
	{
		continue;
	}

	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Asset.GetAsset());
	if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
	{
		continue;
	}

	TArray<UWidget> AllWidgets;
	WidgetBP.WidgetTree.GetAllWidgets(AllWidgets);
	bool bMutated = false;

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UImage ImgWidget = Cast<UImage>(AllWidgets[WIdx]);
		if (ImgWidget != nullptr)
		{
			FSlateBrush Brush = ImgWidget.GetBrush();
			UObject Resource = Brush.GetResourceObject();
			if (Resource != nullptr)
			{
				FString NewPath;
				if (LegacyToThemeBrushMap.Find(Resource.GetPathName(), NewPath))
				{
					UTexture2D ThemeTex = Cast<UTexture2D>(StaticLoadObject(UTexture2D::StaticClass(), nullptr, NewPath));
					if (ThemeTex != nullptr)
					{
						WidgetBP.Modify();
						ImgWidget.Modify();
						Brush.SetResourceObject(ThemeTex);
						Brush.DrawAs = ESlateBrushDrawType::Box;
						Brush.Margin = FMargin(0.25f);
						ImgWidget.SetBrush(Brush);
						bMutated = true;
						UpdatedBrushes += 1;

						FJsonObject Item;
						Item.SetStringField("widgetBlueprint", Asset.PackageName.ToString());
						Item.SetStringField("widget", ImgWidget.GetName());
						Item.SetStringField("newThemeTexture", NewPath);
						BrushMigrations.AddObject(Item);
					}
				}
			}
		}

		UBorder BorderWidget = Cast<UBorder>(AllWidgets[WIdx]);
		if (BorderWidget != nullptr)
		{
			FSlateBrush BorderBrush = BorderWidget.Background;
			UObject BorderRes = BorderBrush.GetResourceObject();
			if (BorderRes != nullptr)
			{
				FString NewPath;
				if (LegacyToThemeBrushMap.Find(BorderRes.GetPathName(), NewPath))
				{
					UTexture2D ThemeTex = Cast<UTexture2D>(StaticLoadObject(UTexture2D::StaticClass(), nullptr, NewPath));
					if (ThemeTex != nullptr)
					{
						WidgetBP.Modify();
						BorderWidget.Modify();
						BorderBrush.SetResourceObject(ThemeTex);
						BorderBrush.DrawAs = ESlateBrushDrawType::Box;
						BorderBrush.Margin = FMargin(0.25f);
						BorderWidget.SetBrush(BorderBrush);
						bMutated = true;
						UpdatedBrushes += 1;

						FJsonObject Item;
						Item.SetStringField("widgetBlueprint", Asset.PackageName.ToString());
						Item.SetStringField("widget", BorderWidget.GetName());
						Item.SetStringField("newThemeTexture", NewPath);
						BrushMigrations.AddObject(Item);
					}
				}
			}
		}
	}

	if (bMutated)
	{
		ModifiedWidgetBPs += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
		FKismetEditorUtilities::CompileBlueprint(WidgetBP);
	}
}

FJsonObject Report;
Report.SetNumberField("updatedBrushes", UpdatedBrushes);
Report.SetNumberField("modifiedWidgetBPs", ModifiedWidgetBPs);
Report.SetArrayField("brushMigrations", BrushMigrations);

UE_LOGFMT(LogAngelscript, Log, "Migrated {} legacy SlateBrush textures to theme 9-slice assets across {} WidgetBlueprints.", UpdatedBrushes, ModifiedWidgetBPs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

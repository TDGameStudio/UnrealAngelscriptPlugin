/**
 * @version v1
 * @summary Batch migrates deprecated UFont references and off-scale font sizes across UMG text widgets onto approved design-system fonts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * batch-migrate-widget-fonts-to-design-system-styles
 */
/**
 * @begin batch-migrate-widget-fonts-to-design-system-styles
 * @summary Replaces legacy font assets and snaps non-standard font sizes on UTextBlock widgets to the approved typographic scale.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

UFont ApprovedFont = Cast<UFont>(StaticLoadObject(UFont::StaticClass(), nullptr, "/Game/UI/Fonts/Font_DesignSystemSans.Font_DesignSystemSans"));
TArray<float32> ApprovedScaleSizes;
ApprovedScaleSizes.Add(12.0f);
ApprovedScaleSizes.Add(14.0f);
ApprovedScaleSizes.Add(16.0f);
ApprovedScaleSizes.Add(20.0f);
ApprovedScaleSizes.Add(24.0f);
ApprovedScaleSizes.Add(32.0f);

int32 UpdatedFontAssets = 0;
int32 SnappedFontSizes = 0;
int32 ModifiedWidgetBPs = 0;
FJsonArray FontMigrations;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("WidgetBlueprint"))
	{
		continue;
	}

	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Asset.GetAsset());
	if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr || ApprovedFont == nullptr)
	{
		continue;
	}

	TArray<UWidget> AllWidgets;
	WidgetBP.WidgetTree.GetAllWidgets(AllWidgets);
	bool bAssetChanged = false;

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UTextBlock TextWidget = Cast<UTextBlock>(AllWidgets[WIdx]);
		if (TextWidget == nullptr)
		{
			continue;
		}

		FSlateFontInfo FontInfo = TextWidget.GetFont();
		bool bFontChanged = false;

		if (FontInfo.FontObject != ApprovedFont)
		{
			FontInfo.FontObject = ApprovedFont;
			UpdatedFontAssets += 1;
			bFontChanged = true;
		}

		float32 ClosestSize = ApprovedScaleSizes[0];
		float32 MinDelta = FMath::Abs(FontInfo.Size - ClosestSize);
		for (int32 SIdx = 1; SIdx < ApprovedScaleSizes.Num(); ++SIdx)
		{
			float32 Delta = FMath::Abs(FontInfo.Size - ApprovedScaleSizes[SIdx]);
			if (Delta < MinDelta)
			{
				MinDelta = Delta;
				ClosestSize = ApprovedScaleSizes[SIdx];
			}
		}

		if (MinDelta > 0.01f)
		{
			FontInfo.Size = ClosestSize;
			SnappedFontSizes += 1;
			bFontChanged = true;
		}

		if (bFontChanged)
		{
			WidgetBP.Modify();
			TextWidget.Modify();
			TextWidget.SetFont(FontInfo);
			bAssetChanged = true;

			FJsonObject Item;
			Item.SetStringField("widgetBlueprint", Asset.PackageName.ToString());
			Item.SetStringField("widget", TextWidget.GetName());
			Item.SetNumberField("finalFontSize", FontInfo.Size);
			FontMigrations.AddObject(Item);
		}
	}

	if (bAssetChanged)
	{
		ModifiedWidgetBPs += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
		FKismetEditorUtilities::CompileBlueprint(WidgetBP);
	}
}

FJsonObject Report;
Report.SetNumberField("updatedFontAssets", UpdatedFontAssets);
Report.SetNumberField("snappedFontSizes", SnappedFontSizes);
Report.SetNumberField("modifiedWidgetBPs", ModifiedWidgetBPs);
Report.SetArrayField("fontMigrations", FontMigrations);

UE_LOGFMT(LogAngelscript, Log, "Migrated {} legacy font references and snapped {} off-scale sizes across {} WidgetBlueprints.", UpdatedFontAssets, SnappedFontSizes, ModifiedWidgetBPs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

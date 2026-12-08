/**
 * @version v1
 * @summary Applies a unified dark sci-fi design-system palette and button tint styles across all AI-generated WidgetBlueprints under /Game/UI/Generated.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * apply-design-system-theme-to-generated-widgets
 */
/**
 * @begin apply-design-system-theme-to-generated-widgets
 * @summary Iterates WidgetBlueprints in /Game/UI/Generated, standardizes UBorder surface colors, UButton hover/pressed tints, and UTextBlock foreground colors, then recompiles.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/Generated"), Assets, true);

FLinearColor SurfaceColor(0.05f, 0.07f, 0.11f, 0.90f);
FLinearColor AccentButtonBg(0.14f, 0.22f, 0.36f, 1.0f);
FSlateColor PrimaryTextColor(FLinearColor(0.92f, 0.95f, 0.99f, 1.0f));

int32 ProcessedWidgetBPs = 0;
int32 BordersThemed = 0;
int32 ButtonsThemed = 0;
int32 TextsThemed = 0;
FJsonArray UpdatedAssets;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Index].GetAsset());
	if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
	{
		continue;
	}

	TArray<UWidget> Widgets;
	WidgetBP.WidgetTree.GetAllWidgets(Widgets);
	if (Widgets.Num() == 0)
	{
		continue;
	}

	WidgetBP.Modify();
	ProcessedWidgetBPs += 1;
	int32 AssetChanges = 0;

	for (int32 WIdx = 0; WIdx < Widgets.Num(); ++WIdx)
	{
		UWidget Widget = Widgets[WIdx];

		UBorder BorderWidget = Cast<UBorder>(Widget);
		if (BorderWidget != nullptr)
		{
			BorderWidget.SetBrushColor(SurfaceColor);
			BordersThemed += 1;
			AssetChanges += 1;
			continue;
		}

		UButton ButtonWidget = Cast<UButton>(Widget);
		if (ButtonWidget != nullptr)
		{
			ButtonWidget.SetBackgroundColor(AccentButtonBg);
			ButtonsThemed += 1;
			AssetChanges += 1;
			continue;
		}

		UTextBlock TextWidget = Cast<UTextBlock>(Widget);
		if (TextWidget != nullptr)
		{
			TextWidget.SetColorAndOpacity(PrimaryTextColor);
			TextsThemed += 1;
			AssetChanges += 1;
		}
	}

	if (AssetChanges > 0)
	{
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
		FKismetEditorUtilities::CompileBlueprint(WidgetBP);
		UpdatedAssets.AddString(WidgetBP.GetPathName());
	}
}

FJsonObject Report;
Report.SetNumberField("processedWidgetBPs", ProcessedWidgetBPs);
Report.SetNumberField("bordersThemed", BordersThemed);
Report.SetNumberField("buttonsThemed", ButtonsThemed);
Report.SetNumberField("textsThemed", TextsThemed);
Report.SetArrayField("updatedAssets", UpdatedAssets);

UE_LOGFMT(LogAngelscript, Log, "Applied design-system theme across {} WidgetBlueprints ({} borders, {} buttons, {} texts).", UpdatedAssets.Num(), BordersThemed, ButtonsThemed, TextsThemed);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

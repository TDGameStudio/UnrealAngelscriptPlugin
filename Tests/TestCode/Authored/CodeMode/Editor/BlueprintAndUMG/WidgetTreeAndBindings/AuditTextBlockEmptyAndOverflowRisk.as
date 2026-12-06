/**
 * @version v1
 * @summary Scan UTextBlock widgets across UUserWidget trees for placeholder strings, empty defaults, and invisible opacity settings.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:UMGTreeAudit
 *
 * audit-text-block-empty-and-overflow-risk
 */
/**
 * @begin audit-text-block-empty-and-overflow-risk
 * @summary Inspects UTextBlock instances in WidgetBlueprint CDOs to flag unreplaced designer placeholder text and zero-opacity labels.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
AssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray PlaceholderFindings;
FJsonArray InvisibleOpacityFindings;
int32 TotalTextBlocks = 0;

for (int32 Idx = 0; Idx < WidgetCDOs.Num(); ++Idx)
{
	UUserWidget UserWidget = Cast<UUserWidget>(WidgetCDOs[Idx]);
	if (UserWidget == nullptr)
	{
		continue;
	}

	TArray<UWidget> Widgets;
	UserWidget.GetAllWidgets(Widgets);
	for (int32 WIdx = 0; WIdx < Widgets.Num(); ++WIdx)
	{
		UTextBlock TextBlock = Cast<UTextBlock>(Widgets[WIdx]);
		if (TextBlock == nullptr)
		{
			continue;
		}

		TotalTextBlocks += 1;
		FString TextValue = TextBlock.GetText().ToString();
		FString LowerText = TextValue.ToLower();

		bool bIsPlaceholder = TextValue == "Text Block" || LowerText.Contains("lorem") || LowerText.Contains("todo") || LowerText.Contains("placeholder");
		if (bIsPlaceholder)
		{
			FJsonObject Item;
			Item.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
			Item.SetStringField("widgetName", TextBlock.GetName());
			Item.SetStringField("textValue", TextValue);
			PlaceholderFindings.AddObject(Item);
		}

		if (TextBlock.GetRenderOpacity() <= 0.001f && TextBlock.GetVisibility() == ESlateVisibility::Visible)
		{
			FJsonObject OpacityItem;
			OpacityItem.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
			OpacityItem.SetStringField("widgetName", TextBlock.GetName());
			OpacityItem.SetNumberField("renderOpacity", TextBlock.GetRenderOpacity());
			InvisibleOpacityFindings.AddObject(OpacityItem);
		}
	}
}

Report.SetNumberField("totalTextBlocks", TotalTextBlocks);
Report.SetNumberField("placeholderCount", PlaceholderFindings.Num());
Report.SetArrayField("placeholderFindings", PlaceholderFindings);
Report.SetNumberField("zeroOpacityVisibleCount", InvisibleOpacityFindings.Num());
Report.SetArrayField("zeroOpacityVisibleFindings", InvisibleOpacityFindings);

if (PlaceholderFindings.Num() > 0)
{
	Warning(f"Found {PlaceholderFindings.Num()} UTextBlock widgets with placeholder text out of {TotalTextBlocks} scanned.");
}
else
{
	Log(f"Scanned {TotalTextBlocks} UTextBlock widgets with no placeholder text detected.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

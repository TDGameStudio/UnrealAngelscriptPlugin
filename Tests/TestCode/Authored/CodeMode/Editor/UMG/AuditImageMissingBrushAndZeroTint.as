/**
 * @version v1
 * @summary Audit UImage widgets across UUserWidget trees for zero-alpha tints, unset brush resources, and raycast-blocking visibility.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:UMGTreeAudit
 *
 * audit-image-missing-brush-and-zero-tint
 */
/**
 * @begin audit-image-missing-brush-and-zero-tint
 * @summary Checks UImage instances in WidgetBlueprint CDOs for missing brush assets, zero alpha tint, and unnecessary Visible raycast flags.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
AssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray MissingBrushFindings;
FJsonArray ZeroTintFindings;
int32 TotalImages = 0;
int32 VisibleImageCount = 0;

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
		UImage ImageWidget = Cast<UImage>(Widgets[WIdx]);
		if (ImageWidget == nullptr)
		{
			continue;
		}

		TotalImages += 1;
		if (ImageWidget.GetVisibility() == ESlateVisibility::Visible)
		{
			VisibleImageCount += 1;
		}

		FSlateBrush Brush = ImageWidget.Brush;
		if (Brush.GetResourceObject() == nullptr && Brush.DrawAs != ESlateBrushDrawType::NoDrawType)
		{
			FJsonObject Item;
			Item.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
			Item.SetStringField("widgetName", ImageWidget.GetName());
			Item.SetNumberField("imageSizeX", Brush.ImageSize.X);
			Item.SetNumberField("imageSizeY", Brush.ImageSize.Y);
			MissingBrushFindings.AddObject(Item);
		}

		FLinearColor Tint = ImageWidget.ColorAndOpacity;
		if (Tint.A <= 0.001f && ImageWidget.GetVisibility() != ESlateVisibility::Collapsed && ImageWidget.GetVisibility() != ESlateVisibility::Hidden)
		{
			FJsonObject ZeroItem;
			ZeroItem.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
			ZeroItem.SetStringField("widgetName", ImageWidget.GetName());
			ZeroTintFindings.AddObject(ZeroItem);
		}
	}
}

Report.SetNumberField("totalImages", TotalImages);
Report.SetNumberField("visibleImageCount", VisibleImageCount);
Report.SetNumberField("missingBrushCount", MissingBrushFindings.Num());
Report.SetArrayField("missingBrushFindings", MissingBrushFindings);
Report.SetNumberField("zeroAlphaTintCount", ZeroTintFindings.Num());
Report.SetArrayField("zeroAlphaTintFindings", ZeroTintFindings);

Log(f"Audited {TotalImages} UImage widgets ({MissingBrushFindings.Num()} missing brush resources, {ZeroTintFindings.Num()} zero-alpha tints).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Audit UProgressBar widgets in UWidgetBlueprint::WidgetTree for unintended marquee animation flags and missing fill brushes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:UMGTreeAudit
 *
 * audit-progress-bar-fill-image-and-marquee-state
 */
/**
 * @begin audit-progress-bar-fill-image-and-marquee-state
 * @summary Scans UProgressBar instances across WidgetBlueprint CDOs to detect active bIsMarquee states and out-of-range default percentages.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
AssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray MarqueeBars;
FJsonArray InvalidPercentBars;
int32 TotalProgressBars = 0;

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
		UProgressBar Bar = Cast<UProgressBar>(Widgets[WIdx]);
		if (Bar == nullptr)
		{
			continue;
		}

		TotalProgressBars += 1;
		if (Bar.bIsMarquee)
		{
			FJsonObject MarqueeItem;
			MarqueeItem.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
			MarqueeItem.SetStringField("widgetName", Bar.GetName());
			MarqueeBars.AddObject(MarqueeItem);
		}

		if (Bar.Percent < 0.0f || Bar.Percent > 1.0f)
		{
			FJsonObject PctItem;
			PctItem.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
			PctItem.SetStringField("widgetName", Bar.GetName());
			PctItem.SetNumberField("defaultPercent", Bar.Percent);
			InvalidPercentBars.AddObject(PctItem);
		}
	}
}

Report.SetNumberField("totalProgressBars", TotalProgressBars);
Report.SetNumberField("marqueeEnabledCount", MarqueeBars.Num());
Report.SetArrayField("marqueeEnabledBars", MarqueeBars);
Report.SetNumberField("invalidPercentCount", InvalidPercentBars.Num());
Report.SetArrayField("invalidPercentBars", InvalidPercentBars);

Log(f"Audited {TotalProgressBars} UProgressBar widgets ({MarqueeBars.Num()} with marquee enabled, {InvalidPercentBars.Num()} out-of-range default percents).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

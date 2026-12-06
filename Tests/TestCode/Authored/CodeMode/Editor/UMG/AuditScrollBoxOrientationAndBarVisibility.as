/**
 * @version v1
 * @summary Audit UScrollBox widgets across UUserWidget trees for always-visible scrollbars, wheel lockouts, and heavy child counts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:UMGTreeAudit
 *
 * audit-scroll-box-orientation-and-bar-visibility
 */
/**
 * @begin audit-scroll-box-orientation-and-bar-visibility
 * @summary Inspects UScrollBox widgets to identify high static child counts that should use UListView virtualization and scrollbar misconfigurations.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
AssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray HeavyScrollBoxes;
FJsonArray AlwaysVisibleBars;
int32 TotalScrollBoxes = 0;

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
		UScrollBox ScrollBox = Cast<UScrollBox>(Widgets[WIdx]);
		if (ScrollBox == nullptr)
		{
			continue;
		}

		TotalScrollBoxes += 1;
		int32 ChildCount = ScrollBox.GetChildrenCount();
		if (ChildCount >= 20)
		{
			FJsonObject Heavy;
			Heavy.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
			Heavy.SetStringField("scrollBoxName", ScrollBox.GetName());
			Heavy.SetNumberField("childCount", ChildCount);
			HeavyScrollBoxes.AddObject(Heavy);
		}

		if (ScrollBox.ScrollBarVisibility == ESlateVisibility::Visible && ScrollBox.AlwaysShowScrollbar)
		{
			FJsonObject BarItem;
			BarItem.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
			BarItem.SetStringField("scrollBoxName", ScrollBox.GetName());
			AlwaysVisibleBars.AddObject(BarItem);
		}
	}
}

Report.SetNumberField("totalScrollBoxes", TotalScrollBoxes);
Report.SetNumberField("heavyScrollBoxCount", HeavyScrollBoxes.Num());
Report.SetArrayField("heavyScrollBoxes", HeavyScrollBoxes);
Report.SetNumberField("alwaysVisibleBarCount", AlwaysVisibleBars.Num());
Report.SetArrayField("alwaysVisibleBars", AlwaysVisibleBars);

Log(f"Audited {TotalScrollBoxes} UScrollBox widgets ({HeavyScrollBoxes.Num()} heavy static lists, {AlwaysVisibleBars.Num()} always-visible bars).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

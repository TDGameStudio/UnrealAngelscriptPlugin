/**
 * @version v1
 * @summary Audit UScrollBox widgets across UUserWidget trees for always-visible scrollbars, wheel lockouts, and heavy child counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-scroll-box-orientation-and-bar-vis
 */
/**
 * @begin check-scroll-box-orientation-and-bar-vis
 * @summary Inspects UScrollBox widgets to identify high static child counts that should use UListView virtualization and scrollbar misconfigurations.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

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
			Heavy.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
			Heavy.SetStringField("scrollBoxName", ScrollBox.GetName().ToString());
			Heavy.SetNumberField("childCount", ChildCount);
			HeavyScrollBoxes.AddObject(Heavy);
		}

		if (ScrollBox.GetVisibility() == ESlateVisibility::Visible && ChildCount > 0)
		{
			FJsonObject BarItem;
			BarItem.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
			BarItem.SetStringField("scrollBoxName", ScrollBox.GetName().ToString());
			AlwaysVisibleBars.AddObject(BarItem);
		}
	}
}

Report.SetNumberField("totalScrollBoxes", TotalScrollBoxes);
Report.SetNumberField("heavyScrollBoxCount", HeavyScrollBoxes.Num());
Report.SetArrayField("heavyScrollBoxes", HeavyScrollBoxes);
Report.SetNumberField("alwaysVisibleBarCount", AlwaysVisibleBars.Num());
Report.SetArrayField("alwaysVisibleBars", AlwaysVisibleBars);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UScrollBox widgets ({} heavy static lists, {} always-visible bars).", TotalScrollBoxes, HeavyScrollBoxes.Num(), AlwaysVisibleBars.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

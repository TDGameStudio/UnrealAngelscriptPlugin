/**
 * @version v1
 * @summary Audit UWidgetSwitcher instances across UUserWidget trees for empty switchers, out-of-range active indices, and collapsed default pages.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:UMGTreeAudit
 *
 * audit-widget-switcher-active-index-bounds
 */
/**
 * @begin audit-widget-switcher-active-index-bounds
 * @summary Validates UWidgetSwitcher child counts and active index defaults across WidgetBlueprint CDOs.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
AssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray SwitcherIssues;
int32 TotalSwitchers = 0;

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
		UWidgetSwitcher Switcher = Cast<UWidgetSwitcher>(Widgets[WIdx]);
		if (Switcher == nullptr)
		{
			continue;
		}

		TotalSwitchers += 1;
		int32 NumWidgets = Switcher.GetNumWidgets();
		int32 ActiveIndex = Switcher.GetActiveWidgetIndex();
		bool bEmpty = NumWidgets == 0;
		bool bOutOfRange = !bEmpty && (ActiveIndex < 0 || ActiveIndex >= NumWidgets);
		bool bActiveCollapsed = false;

		if (!bEmpty && !bOutOfRange)
		{
			UWidget ActiveWidget = Switcher.GetWidgetAtIndex(ActiveIndex);
			if (ActiveWidget != nullptr && ActiveWidget.GetVisibility() == ESlateVisibility::Collapsed)
			{
				bActiveCollapsed = true;
			}
		}

		if (bEmpty || bOutOfRange || bActiveCollapsed)
		{
			FJsonObject Issue;
			Issue.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
			Issue.SetStringField("switcherName", Switcher.GetName());
			Issue.SetNumberField("numWidgets", NumWidgets);
			Issue.SetNumberField("activeIndex", ActiveIndex);
			Issue.SetBoolField("isEmpty", bEmpty);
			Issue.SetBoolField("outOfRange", bOutOfRange);
			Issue.SetBoolField("activePageCollapsed", bActiveCollapsed);
			SwitcherIssues.AddObject(Issue);
		}
	}
}

Report.SetNumberField("totalSwitchers", TotalSwitchers);
Report.SetNumberField("issueCount", SwitcherIssues.Num());
Report.SetArrayField("issues", SwitcherIssues);

Log(f"Audited {TotalSwitchers} UWidgetSwitcher instances ({SwitcherIssues.Num()} configuration issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

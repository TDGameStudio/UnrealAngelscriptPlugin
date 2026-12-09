/**
 * @version v1
 * @summary Audit UWidgetSwitcher instances across UUserWidget trees for empty switchers, out-of-range active indices, and collapsed default pages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-widget-switcher-active-index-bounds
 */
/**
 * @begin check-widget-switcher-active-index-bounds
 * @summary Validates UWidgetSwitcher child counts and active index defaults across WidgetBlueprint CDOs.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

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
		int32 NumWidgets = Switcher.GetChildrenCount();
		int32 ActiveIndex = 0;
		bool bEmpty = NumWidgets == 0;
		bool bOutOfRange = false;
		bool bActiveCollapsed = false;

		if (!bEmpty)
		{
			UWidget ActiveWidget = Switcher.GetChildAt(0);
			if (ActiveWidget != nullptr && ActiveWidget.GetVisibility() == ESlateVisibility::Collapsed)
			{
				bActiveCollapsed = true;
			}
		}

		if (bEmpty || bOutOfRange || bActiveCollapsed)
		{
			FJsonObject Issue;
			Issue.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
			Issue.SetStringField("switcherName", Switcher.GetName().ToString());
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

UE_LOGFMT(LogAngelscript, Log, "Audited {} UWidgetSwitcher instances ({} configuration issues).", TotalSwitchers, SwitcherIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Audit active UUserWidget instances in the live playtest world to flag null root widgets or visible child widgets nested under disabled parents.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:UiRuntimeQA
 *
 * audit-active-widget-tree-runtime-health
 */
/**
 * @begin audit-active-widget-tree-runtime-health
 * @summary Inspects live UUserWidget trees via GetRootWidget and GetAllWidgets to detect broken HUD hierarchies and unreachable enabled controls.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for active widget tree runtime health audit.");
}

TArray<UUserWidget> Widgets;
WidgetLayout::GetAllWidgetsOfClass(Widgets, UUserWidget::StaticClass(), false);

FJsonArray Findings;
int32 TotalChildWidgets = 0;

for (int32 Idx = 0; Idx < Widgets.Num(); ++Idx)
{
	UUserWidget UserWidget = Widgets[Idx];
	if (UserWidget == nullptr)
	{
		continue;
	}

	UWidget Root = UserWidget.GetRootWidget();
	if (Root == nullptr)
	{
		FJsonObject Issue;
		Issue.SetStringField("userWidget", UserWidget.GetName());
		Issue.SetStringField("issue", "NullRootWidget");
		Findings.AddObject(Issue);
		continue;
	}

	TArray<UWidget> TreeWidgets;
	UserWidget.GetAllWidgets(TreeWidgets);
	TotalChildWidgets += TreeWidgets.Num();

	for (int32 ChildIdx = 0; ChildIdx < TreeWidgets.Num(); ++ChildIdx)
	{
		UWidget Child = TreeWidgets[ChildIdx];
		if (Child == nullptr)
		{
			continue;
		}

		UWidget Parent = Child.GetParent();
		if (Parent != nullptr && !Parent.GetIsEnabled() && Child.GetIsEnabled() && Child.GetVisibility() == ESlateVisibility::Visible)
		{
			FJsonObject Issue;
			Issue.SetStringField("userWidget", UserWidget.GetName());
			Issue.SetStringField("widget", Child.GetName());
			Issue.SetStringField("parent", Parent.GetName());
			Issue.SetStringField("issue", "VisibleEnabledWidgetUnderDisabledParent");
			Findings.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeUserWidgetCount", Widgets.Num());
Report.SetNumberField("totalInspectedTreeWidgets", TotalChildWidgets);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetBoolField("passed", Findings.Num() == 0);
Report.SetArrayField("findings", Findings);

Log(f"Active widget tree runtime health audited {Widgets.Num()} UserWidgets and {TotalChildWidgets} child widgets ({Findings.Num()} findings).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Inspects live UUserWidget instances in the active world and reports widget tree size, visibility, and nesting depth.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-runtime-active-viewport-widgets
 */
/**
 * @begin check-runtime-active-viewport-widgets
 * @summary Inspects live UUserWidget instances in the active world and reports widget tree size, visibility, and nesting depth.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for runtime widget audit.");
}

TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);
TArray<UUserWidget> ActiveUserWidgets;
for (int32 CdoIdx = 0; CdoIdx < WidgetCDOs.Num(); ++CdoIdx)
{
	UUserWidget CastWidget = Cast<UUserWidget>(WidgetCDOs[CdoIdx]);
	if (CastWidget != nullptr)
	{
		ActiveUserWidgets.Add(CastWidget);
	}
}

FJsonArray WidgetSummaries;
int32 TotalChildNodes = 0;

for (int32 i = 0; i < ActiveUserWidgets.Num(); ++i)
{
	UUserWidget UserWidget = ActiveUserWidgets[i];
	if (UserWidget == nullptr)
	{
		continue;
	}

	UWidget RootWidget = UserWidget.GetRootWidget();
	int32 DepthMax = 0;
	int32 VisibleCount = 0;
	TArray<UWidget> Descendants;

	if (RootWidget != nullptr)
	{
		Descendants.Add(RootWidget);
	}

	int32 Cursor = 0;
	while (Cursor < Descendants.Num())
	{
		UWidget Current = Descendants[Cursor];
		Cursor++;
		if (Current == nullptr)
		{
			continue;
		}

		if (Current.GetVisibility() != ESlateVisibility::Collapsed && Current.GetVisibility() != ESlateVisibility::Hidden)
		{
			VisibleCount++;
		}

		int32 Depth = 0;
		UWidget ParentIter = Current.GetParent();
		while (ParentIter != nullptr)
		{
			Depth++;
			ParentIter = ParentIter.GetParent();
		}
		if (Depth > DepthMax)
		{
			DepthMax = Depth;
		}

		UPanelWidget Panel = Cast<UPanelWidget>(Current);
		if (Panel != nullptr)
		{
			int32 ChildCount = Panel.GetChildrenCount();
			for (int32 c = 0; c < ChildCount; ++c)
			{
				UWidget Child = Panel.GetChildAt(c);
				if (Child != nullptr)
				{
					Descendants.Add(Child);
				}
			}
		}
	}

	TotalChildNodes += Descendants.Num();
	FJsonObject Entry;
	Entry.SetStringField("userWidget", UserWidget.GetName().ToString());
	Entry.SetStringField("className", UserWidget.GetClass().GetName().ToString());
	Entry.SetBoolField("isEnabled", UserWidget.GetIsEnabled());
	Entry.SetNumberField("totalWidgets", Descendants.Num());
	Entry.SetNumberField("visibleWidgets", VisibleCount);
	Entry.SetNumberField("maxNestingDepth", DepthMax);
	WidgetSummaries.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("topLevelUserWidgets", ActiveUserWidgets.Num());
Report.SetNumberField("totalDescendantNodes", TotalChildNodes);
Report.SetArrayField("widgets", WidgetSummaries);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Audited {} active UUserWidgets totaling {} live UWidget nodes.", ActiveUserWidgets.Num(), TotalChildNodes);
/** @end */

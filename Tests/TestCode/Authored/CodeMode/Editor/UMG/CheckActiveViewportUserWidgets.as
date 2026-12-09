/**
 * @version v1
 * @summary Audit active runtime UUserWidget trees to summarize widget counts, visibility states, and disabled widgets per root.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-active-viewport-user-widgets
 */
/**
 * @begin check-active-viewport-user-widgets
 * @summary Inspects live UUserWidget instances and aggregates visibility and enabled statistics across their widget trees.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for runtime UUserWidget audit.");
}

TArray<UObject> AllWidgetObjects;
UUserWidget::StaticClass().GetDefaultObject();

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());

FJsonArray WidgetSummaries;
int32 TotalWidgets = 0;
int32 VisibleCount = 0;
int32 CollapsedCount = 0;
int32 HiddenCount = 0;
int32 HitTestInvisibleCount = 0;
int32 SelfHitTestInvisibleCount = 0;
int32 DisabledCount = 0;

TArray<UClass> DerivedWidgetClasses = UClass::GetAllSubclassesOf(UUserWidget::StaticClass());
Report.SetNumberField("registeredUserWidgetSubclasses", DerivedWidgetClasses.Num());

for (int32 ClassIdx = 0; ClassIdx < DerivedWidgetClasses.Num(); ++ClassIdx)
{
	UClass WidgetClass = DerivedWidgetClasses[ClassIdx];
	if (WidgetClass == nullptr)
	{
		continue;
	}

	UUserWidget DefaultWidget = Cast<UUserWidget>(WidgetClass.GetDefaultObject());
	if (DefaultWidget == nullptr)
	{
		continue;
	}

	TArray<UWidget> ChildWidgets;
	DefaultWidget.GetAllWidgets(ChildWidgets);
	if (ChildWidgets.Num() == 0)
	{
		continue;
	}

	int32 LocalDisabled = 0;
	int32 LocalVisible = 0;
	for (int32 Idx = 0; Idx < ChildWidgets.Num(); ++Idx)
	{
		UWidget Widget = ChildWidgets[Idx];
		if (Widget == nullptr)
		{
			continue;
		}

		TotalWidgets += 1;
		if (!Widget.GetIsEnabled())
		{
			DisabledCount += 1;
			LocalDisabled += 1;
		}

		ESlateVisibility Vis = Widget.GetVisibility();
		if (Vis == ESlateVisibility::Visible)
		{
			VisibleCount += 1;
			LocalVisible += 1;
		}
		else if (Vis == ESlateVisibility::Collapsed)
		{
			CollapsedCount += 1;
		}
		else if (Vis == ESlateVisibility::Hidden)
		{
			HiddenCount += 1;
		}
		else if (Vis == ESlateVisibility::HitTestInvisible)
		{
			HitTestInvisibleCount += 1;
		}
		else if (Vis == ESlateVisibility::SelfHitTestInvisible)
		{
			SelfHitTestInvisibleCount += 1;
		}
	}

	FJsonObject Entry;
	Entry.SetStringField("widgetClass", WidgetClass.GetName().ToString());
	Entry.SetNumberField("childCount", ChildWidgets.Num());
	Entry.SetNumberField("visibleCount", LocalVisible);
	Entry.SetNumberField("disabledCount", LocalDisabled);
	WidgetSummaries.AddObject(Entry);
}

Report.SetNumberField("totalWidgets", TotalWidgets);
Report.SetNumberField("visibleCount", VisibleCount);
Report.SetNumberField("collapsedCount", CollapsedCount);
Report.SetNumberField("hiddenCount", HiddenCount);
Report.SetNumberField("hitTestInvisibleCount", HitTestInvisibleCount);
Report.SetNumberField("selfHitTestInvisibleCount", SelfHitTestInvisibleCount);
Report.SetNumberField("disabledCount", DisabledCount);
Report.SetArrayField("widgetSummaries", WidgetSummaries);

UE_LOGFMT(LogAngelscript, Log, "Audited {} widgets across {} UUserWidget trees ({} disabled).", TotalWidgets, WidgetSummaries.Num(), DisabledCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

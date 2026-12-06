/**
 * @version v1
 * @summary Detects live decorative UImage and UTextBlock widgets left as Visible instead of HitTestInvisible at runtime.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:UMGTreeAudit
 *
 * audit-runtime-visibility-and-hit-test-waste
 */
/**
 * @begin audit-runtime-visibility-and-hit-test-waste
 * @summary Detects live decorative UImage and UTextBlock widgets left as Visible instead of HitTestInvisible at runtime.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for hit-test visibility audit.");
}

TArray<UUserWidget> UserWidgets;
WidgetBlueprint::GetAllWidgetsOfClass(World, UserWidgets, UUserWidget::StaticClass(), false);

FJsonArray HitTestWaste;
int32 DecorativeChecked = 0;

for (int32 i = 0; i < UserWidgets.Num(); ++i)
{
	UUserWidget UW = UserWidgets[i];
	if (UW == nullptr || UW.GetRootWidget() == nullptr)
	{
		continue;
	}

	TArray<UWidget> Queue;
	Queue.Add(UW.GetRootWidget());
	int32 Idx = 0;

	while (Idx < Queue.Num())
	{
		UWidget Node = Queue[Idx];
		Idx++;
		if (Node == nullptr)
		{
			continue;
		}

		bool bIsDecorative = Cast<UTextBlock>(Node) != nullptr || Cast<UImage>(Node) != nullptr || Cast<UOverlay>(Node) != nullptr;
		if (bIsDecorative)
		{
			DecorativeChecked++;
			if (Node.GetVisibility() == ESlateVisibility::Visible && Node.GetIsEnabled())
			{
				FJsonObject Entry;
				Entry.SetStringField("ownerWidget", UW.GetName());
				Entry.SetStringField("widgetName", Node.GetName());
				Entry.SetStringField("widgetClass", Node.GetClass().GetName());
				Entry.SetStringField("recommendedVisibility", "HitTestInvisible");
				HitTestWaste.AddObject(Entry);
			}
		}

		UPanelWidget Panel = Cast<UPanelWidget>(Node);
		if (Panel != nullptr)
		{
			for (int32 c = 0; c < Panel.GetChildrenCount(); ++c)
			{
				UWidget Child = Panel.GetChildAt(c);
				if (Child != nullptr)
				{
					Queue.Add(Child);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("decorativeWidgetsChecked", DecorativeChecked);
Report.SetNumberField("hitTestWasteCount", HitTestWaste.Num());
Report.SetArrayField("hitTestWaste", HitTestWaste);

CodeMode::SetResultJson(Report.SaveToString(false));
Log(f"Checked {DecorativeChecked} live decorative widgets; found {HitTestWaste.Num()} unnecessarily intercepting hit-tests.");
/** @end */

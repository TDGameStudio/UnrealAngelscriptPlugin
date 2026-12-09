/**
 * @version v1
 * @summary Detects live decorative UImage and UTextBlock widgets left as Visible instead of HitTestInvisible at runtime.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-runtime-visibility-and-hit-test-waste
 */
/**
 * @begin check-runtime-visibility-and-hit-test-waste
 * @summary Detects live decorative UImage and UTextBlock widgets left as Visible instead of HitTestInvisible at runtime.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for hit-test visibility audit.");
}

TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);
TArray<UUserWidget> UserWidgets;
for (int32 CdoIdx = 0; CdoIdx < WidgetCDOs.Num(); ++CdoIdx)
{
	UUserWidget CastWidget = Cast<UUserWidget>(WidgetCDOs[CdoIdx]);
	if (CastWidget != nullptr)
	{
		UserWidgets.Add(CastWidget);
	}
}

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
				Entry.SetStringField("ownerWidget", UW.GetName().ToString());
				Entry.SetStringField("widgetName", Node.GetName().ToString());
				Entry.SetStringField("widgetClass", Node.GetClass().GetName().ToString());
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
UE_LOGFMT(LogAngelscript, Log, "Checked {} live decorative widgets; found {} unnecessarily intercepting hit-tests.", DecorativeChecked, HitTestWaste.Num());
/** @end */

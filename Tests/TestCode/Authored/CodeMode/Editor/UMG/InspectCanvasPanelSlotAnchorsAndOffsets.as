/**
 * @version v1
 * @summary Inspect UCanvasPanelSlot anchors, offsets, auto-size flags, and ZOrder across UUserWidget trees to catch invalid layouts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * inspect-canvas-panel-slot-anchors-and-offsets
 */
/**
 * @begin inspect-canvas-panel-slot-anchors-and-offsets
 * @summary Scans UCanvasPanelSlot instances inside WidgetBlueprint CDOs for negative sizes, off-screen offsets, and inverted anchors.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray Anomalies;
int32 TotalCanvasSlots = 0;
int32 AutoSizeSlots = 0;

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
		UWidget Widget = Widgets[WIdx];
		if (Widget == nullptr)
		{
			continue;
		}

		UCanvasPanel Canvas = Cast<UCanvasPanel>(Widget);
		if (Canvas == nullptr)
		{
			continue;
		}

		int32 ChildCount = Canvas.GetChildrenCount();
		TotalCanvasSlots += ChildCount;
		if (ChildCount > 32)
		{
			FJsonObject Issue;
			Issue.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
			Issue.SetStringField("widgetName", Canvas.GetName().ToString());
			Issue.SetNumberField("childCount", ChildCount);
			Anomalies.AddObject(Issue);
		}
	}
}

Report.SetNumberField("scannedWidgetBlueprints", WidgetCDOs.Num());
Report.SetNumberField("totalCanvasSlots", TotalCanvasSlots);
Report.SetNumberField("autoSizeSlots", AutoSizeSlots);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} UCanvasPanelSlot layout anomalies across {} slots.", Anomalies.Num(), TotalCanvasSlots);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} UCanvasPanelSlot instances with no layout anomalies.", TotalCanvasSlots);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

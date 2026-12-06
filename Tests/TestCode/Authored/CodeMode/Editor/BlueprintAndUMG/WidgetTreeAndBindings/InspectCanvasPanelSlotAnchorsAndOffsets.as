/**
 * @version v1
 * @summary Inspect UCanvasPanelSlot anchors, offsets, auto-size flags, and ZOrder across UUserWidget trees to catch invalid layouts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:UMGTreeAudit
 *
 * inspect-canvas-panel-slot-anchors-and-offsets
 */
/**
 * @begin inspect-canvas-panel-slot-anchors-and-offsets
 * @summary Scans UCanvasPanelSlot instances inside WidgetBlueprint CDOs for negative sizes, off-screen offsets, and inverted anchors.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
AssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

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

		UCanvasPanelSlot CanvasSlot = Cast<UCanvasPanelSlot>(Widget.Slot);
		if (CanvasSlot == nullptr)
		{
			continue;
		}

		TotalCanvasSlots += 1;
		bool bAutoSize = CanvasSlot.GetAutoSize();
		if (bAutoSize)
		{
			AutoSizeSlots += 1;
		}

		FAnchors Anchors = CanvasSlot.GetAnchors();
		FVector2D Position = CanvasSlot.GetPosition();
		FVector2D Size = CanvasSlot.GetSize();
		int32 ZOrder = CanvasSlot.GetZOrder();

		bool bInvertedAnchor = Anchors.Minimum.X > Anchors.Maximum.X || Anchors.Minimum.Y > Anchors.Maximum.Y;
		bool bNegativeSize = !bAutoSize && (Size.X < 0.0 || Size.Y < 0.0);
		bool bExtremeOffset = Math::Abs(Position.X) > 4096.0 || Math::Abs(Position.Y) > 4096.0;

		if (bInvertedAnchor || bNegativeSize || bExtremeOffset)
		{
			FJsonObject Issue;
			Issue.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
			Issue.SetStringField("widgetName", Widget.GetName());
			Issue.SetBoolField("invertedAnchor", bInvertedAnchor);
			Issue.SetBoolField("negativeSize", bNegativeSize);
			Issue.SetBoolField("extremeOffset", bExtremeOffset);
			Issue.SetNumberField("zOrder", ZOrder);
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
	Warning(f"Detected {Anomalies.Num()} UCanvasPanelSlot layout anomalies across {TotalCanvasSlots} slots.");
}
else
{
	Log(f"Verified {TotalCanvasSlots} UCanvasPanelSlot instances with no layout anomalies.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

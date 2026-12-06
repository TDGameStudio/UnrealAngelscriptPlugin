/**
 * @version v1
 * @summary Audit UOverlaySlot padding values, alignment settings, and single-child redundant UOverlay wrappers across widget trees.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:UMGTreeAudit
 *
 * audit-overlay-slot-padding-and-alignment
 */
/**
 * @begin audit-overlay-slot-padding-and-alignment
 * @summary Traverses UOverlay and UOverlaySlot instances to flag negative padding, excessive margins, and redundant single-child overlays.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
AssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray PaddingIssues;
FJsonArray SingleChildOverlays;
int32 TotalOverlays = 0;
int32 TotalOverlaySlots = 0;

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

		UOverlay Overlay = Cast<UOverlay>(Widget);
		if (Overlay != nullptr)
		{
			TotalOverlays += 1;
			int32 ChildCount = Overlay.GetChildrenCount();
			if (ChildCount == 1)
			{
				FJsonObject Redundant;
				Redundant.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
				Redundant.SetStringField("overlayName", Overlay.GetName());
				SingleChildOverlays.AddObject(Redundant);
			}
		}

		UOverlaySlot OverlaySlot = Cast<UOverlaySlot>(Widget.Slot);
		if (OverlaySlot != nullptr)
		{
			TotalOverlaySlots += 1;
			FMargin Pad = OverlaySlot.Padding;
			bool bNegativePadding = Pad.Left < 0.0 || Pad.Right < 0.0 || Pad.Top < 0.0 || Pad.Bottom < 0.0;
			bool bExcessivePadding = Pad.Left > 512.0 || Pad.Right > 512.0 || Pad.Top > 512.0 || Pad.Bottom > 512.0;

			if (bNegativePadding || bExcessivePadding)
			{
				FJsonObject Issue;
				Issue.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
				Issue.SetStringField("widgetName", Widget.GetName());
				Issue.SetBoolField("negativePadding", bNegativePadding);
				Issue.SetBoolField("excessivePadding", bExcessivePadding);
				Issue.SetNumberField("padLeft", Pad.Left);
				Issue.SetNumberField("padTop", Pad.Top);
				Issue.SetNumberField("padRight", Pad.Right);
				Issue.SetNumberField("padBottom", Pad.Bottom);
				PaddingIssues.AddObject(Issue);
			}
		}
	}
}

Report.SetNumberField("totalOverlays", TotalOverlays);
Report.SetNumberField("totalOverlaySlots", TotalOverlaySlots);
Report.SetNumberField("singleChildOverlayCount", SingleChildOverlays.Num());
Report.SetArrayField("singleChildOverlays", SingleChildOverlays);
Report.SetNumberField("paddingIssueCount", PaddingIssues.Num());
Report.SetArrayField("paddingIssues", PaddingIssues);

Log(f"Audited {TotalOverlays} UOverlay containers and {TotalOverlaySlots} UOverlaySlot entries ({PaddingIssues.Num()} padding issues, {SingleChildOverlays.Num()} single-child overlays).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

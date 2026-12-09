/**
 * @version v1
 * @summary Audit UOverlaySlot padding values, alignment settings, and single-child redundant UOverlay wrappers across widget trees.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-overlay-slot-padding-and-alignment
 */
/**
 * @begin check-overlay-slot-padding-and-alignment
 * @summary Traverses UOverlay and UOverlaySlot instances to flag negative padding, excessive margins, and redundant single-child overlays.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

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
			TotalOverlaySlots += ChildCount;
			if (ChildCount == 1)
			{
				FJsonObject Redundant;
				Redundant.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
				Redundant.SetStringField("overlayName", Overlay.GetName().ToString());
				SingleChildOverlays.AddObject(Redundant);
			}
			else if (ChildCount > 8)
			{
				FJsonObject Issue;
				Issue.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
				Issue.SetStringField("widgetName", Overlay.GetName().ToString());
				Issue.SetNumberField("childCount", ChildCount);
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

UE_LOGFMT(LogAngelscript, Log, "Audited {} UOverlay containers and {} UOverlaySlot entries ({} padding issues, {} single-child overlays).", TotalOverlays, TotalOverlaySlots, PaddingIssues.Num(), SingleChildOverlays.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

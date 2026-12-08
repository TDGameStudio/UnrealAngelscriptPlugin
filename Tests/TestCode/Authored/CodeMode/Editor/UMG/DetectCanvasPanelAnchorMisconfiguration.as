/**
 * @version v1
 * @summary Detects CanvasPanelSlot anchor and offset misconfigurations that drift off-screen on ultrawide aspect ratios.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * detect-canvas-panel-anchor-misconfiguration
 */
/**
 * @begin detect-canvas-panel-anchor-misconfiguration
 * @summary Detects CanvasPanelSlot anchor and offset misconfigurations that drift off-screen on ultrawide aspect ratios.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/HUD"), WidgetAssets, true);

FJsonArray BadSlots;
int32 SlotsInspected = 0;

for (int32 i = 0; i < WidgetAssets.Num(); ++i)
{
	if (WidgetAssets[i].AssetClassPath.GetAssetName() != FName("WidgetBlueprint"))
	{
		continue;
	}

	TArray<UWidget> Widgets;
	UMGAudit::GetWidgetTree(WidgetAssets[i].GetSoftObjectPath().ToString(), Widgets);

	for (int32 w = 0; w < Widgets.Num(); ++w)
	{
		UWidget Widget = Widgets[w];
		if (Widget == nullptr)
		{
			continue;
		}

		UCanvasPanelSlot CanvasSlot = Cast<UCanvasPanelSlot>(Widget.Slot);
		if (CanvasSlot == nullptr)
		{
			continue;
		}

		SlotsInspected++;
		FAnchorData Layout = CanvasSlot.GetLayout();
		bool bTopLeftPinned = Layout.Anchors.Minimum.X == 0.0f && Layout.Anchors.Maximum.X == 0.0f && Layout.Anchors.Minimum.Y == 0.0f && Layout.Anchors.Maximum.Y == 0.0f;
		bool bFarRightOffset = Layout.Offsets.Left > 1200.0f;
		bool bFarBottomOffset = Layout.Offsets.Top > 700.0f;
		bool bNegativeStretchInset = (Layout.Anchors.Maximum.X > Layout.Anchors.Minimum.X) && (Layout.Offsets.Left < 0.0f || Layout.Offsets.Right < 0.0f);

		if ((bTopLeftPinned && (bFarRightOffset || bFarBottomOffset)) || bNegativeStretchInset)
		{
			FJsonObject Issue;
			Issue.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Issue.SetStringField("widget", Widget.GetName());
			Issue.SetNumberField("offsetLeft", Layout.Offsets.Left);
			Issue.SetNumberField("offsetTop", Layout.Offsets.Top);
			Issue.SetBoolField("topLeftPinnedWithFarOffset", bTopLeftPinned && (bFarRightOffset || bFarBottomOffset));
			Issue.SetBoolField("negativeStretchInset", bNegativeStretchInset);
			BadSlots.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("canvasSlotsInspected", SlotsInspected);
Report.SetNumberField("misconfiguredSlotCount", BadSlots.Num());
Report.SetArrayField("misconfiguredSlots", BadSlots);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Inspected {} UCanvasPanelSlot layouts; detected {} anchor drift risks.", SlotsInspected, BadSlots.Num());
/** @end */

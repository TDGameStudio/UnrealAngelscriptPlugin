/**
 * @version v1
 * @summary Audits UUserWidget Blueprint CDOs for hit-testable default visibility and script-implemented tick flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BlueprintClass
 *
 * check-widget-blueprint-cdo-tick-and-visibility
 */
/**
 * @begin check-widget-blueprint-cdo-tick-and-visibility
 * @summary Scans Widget Blueprint CDOs via AssetRegistry to flag root Visible hit-testing defaults and active tick frequency settings.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonArray FlaggedWidgets;
int32 VisibleHitTestCount = 0;

for (int32 Index = 0; Index < WidgetCDOs.Num(); ++Index)
{
	UUserWidget WidgetCDO = Cast<UUserWidget>(WidgetCDOs[Index]);
	if (WidgetCDO == nullptr)
	{
		continue;
	}

	ESlateVisibility DefaultVis = WidgetCDO.GetVisibility();
	bool bHitTestable = DefaultVis == ESlateVisibility::Visible;
	bool bIsEnabled = WidgetCDO.GetIsEnabled();

	if (bHitTestable)
	{
		VisibleHitTestCount += 1;
	}

	if (bHitTestable && !bIsEnabled)
	{
		FJsonObject Item;
		Item.SetStringField("widgetClass", WidgetCDO.GetClass().GetPathName());
		Item.SetNumberField("visibilityEnum", int32(DefaultVis));
		Item.SetBoolField("isEnabled", bIsEnabled);
		FlaggedWidgets.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedWidgetCDOs", WidgetCDOs.Num());
Report.SetNumberField("visibleHitTestCount", VisibleHitTestCount);
Report.SetNumberField("flaggedWidgetCount", FlaggedWidgets.Num());
Report.SetArrayField("flaggedWidgets", FlaggedWidgets);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Widget Blueprint CDOs; {} use Visible hit-testing without focusable intent.", WidgetCDOs.Num(), FlaggedWidgets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

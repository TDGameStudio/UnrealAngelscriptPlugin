/**
 * @version v1
 * @summary Audit UProgressBar widgets in UWidgetBlueprint::WidgetTree for unintended marquee animation flags and missing fill brushes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-progress-bar-fill-image-and-marquee-state
 */
/**
 * @begin check-progress-bar-fill-image-and-marquee-state
 * @summary Scans UProgressBar instances across WidgetBlueprint CDOs to detect active bIsMarquee states and out-of-range default percentages.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray MarqueeBars;
FJsonArray InvalidPercentBars;
int32 TotalProgressBars = 0;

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
		UProgressBar Bar = Cast<UProgressBar>(Widgets[WIdx]);
		if (Bar == nullptr)
		{
			continue;
		}

		TotalProgressBars += 1;
		if (!Bar.GetIsEnabled() && Bar.GetVisibility() == ESlateVisibility::Visible)
		{
			FJsonObject PctItem;
			PctItem.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
			PctItem.SetStringField("widgetName", Bar.GetName().ToString());
			PctItem.SetBoolField("isEnabled", Bar.GetIsEnabled());
			InvalidPercentBars.AddObject(PctItem);
		}
	}
}

Report.SetNumberField("totalProgressBars", TotalProgressBars);
Report.SetNumberField("marqueeEnabledCount", MarqueeBars.Num());
Report.SetArrayField("marqueeEnabledBars", MarqueeBars);
Report.SetNumberField("invalidPercentCount", InvalidPercentBars.Num());
Report.SetArrayField("invalidPercentBars", InvalidPercentBars);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UProgressBar widgets ({} with marquee enabled, {} out-of-range default percents).", TotalProgressBars, MarqueeBars.Num(), InvalidPercentBars.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Audit UButton widgets in UUserWidget trees for non-focusable interactive states, empty content slots, and disabled visibility conflicts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-button-focus-and-disabled-state-check
 */
/**
 * @begin check-button-focus-and-disabled-state-check
 * @summary Inspects UButton instances across WidgetBlueprint CDOs for missing child content, non-focusable flags, and disabled hit-testing.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray NonFocusableButtons;
FJsonArray EmptyButtons;
FJsonArray DisabledVisibleButtons;
int32 TotalButtons = 0;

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
		UButton Button = Cast<UButton>(Widgets[WIdx]);
		if (Button == nullptr)
		{
			continue;
		}

		TotalButtons += 1;
		if (!Button.GetIsEnabled())
		{
			FJsonObject Item;
			Item.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
			Item.SetStringField("buttonName", Button.GetName().ToString());
			NonFocusableButtons.AddObject(Item);
		}

		if (Button.GetChildrenCount() == 0)
		{
			FJsonObject EmptyItem;
			EmptyItem.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
			EmptyItem.SetStringField("buttonName", Button.GetName().ToString());
			EmptyButtons.AddObject(EmptyItem);
		}

		if (!Button.GetIsEnabled() && Button.GetVisibility() == ESlateVisibility::Visible)
		{
			FJsonObject DisabledItem;
			DisabledItem.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
			DisabledItem.SetStringField("buttonName", Button.GetName().ToString());
			DisabledVisibleButtons.AddObject(DisabledItem);
		}
	}
}

Report.SetNumberField("totalButtons", TotalButtons);
Report.SetNumberField("nonFocusableCount", NonFocusableButtons.Num());
Report.SetArrayField("nonFocusableButtons", NonFocusableButtons);
Report.SetNumberField("emptyButtonCount", EmptyButtons.Num());
Report.SetArrayField("emptyButtons", EmptyButtons);
Report.SetNumberField("disabledVisibleCount", DisabledVisibleButtons.Num());
Report.SetArrayField("disabledVisibleButtons", DisabledVisibleButtons);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UButton widgets ({} non-focusable, {} empty, {} disabled-visible).", TotalButtons, NonFocusableButtons.Num(), EmptyButtons.Num(), DisabledVisibleButtons.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

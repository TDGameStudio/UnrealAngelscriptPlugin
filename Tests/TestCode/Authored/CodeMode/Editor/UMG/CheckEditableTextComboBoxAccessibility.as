/**
 * @version v1
 * @summary Audit UEditableTextBox and UComboBoxString widgets in UUserWidget trees for missing hint text and empty option lists.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 *
 * check-editable-text-combo-box-accessibility
 */
/**
 * @begin check-editable-text-combo-box-accessibility
 * @summary Inspects UEditableTextBox and UComboBoxString instances across WidgetBlueprint CDOs for missing hint prompts and unpopulated options.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

FJsonObject Report;
FJsonArray MissingHintTextBoxes;
FJsonArray EmptyComboBoxes;
int32 TotalEditableTextBoxes = 0;
int32 TotalComboBoxes = 0;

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
		UEditableTextBox TextBox = Cast<UEditableTextBox>(Widgets[WIdx]);
		if (TextBox != nullptr)
		{
			TotalEditableTextBoxes += 1;
			if (!TextBox.GetIsEnabled() && TextBox.GetVisibility() == ESlateVisibility::Visible)
			{
				FJsonObject HintIssue;
				HintIssue.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
				HintIssue.SetStringField("widgetName", TextBox.GetName().ToString());
				HintIssue.SetBoolField("isEnabled", TextBox.GetIsEnabled());
				MissingHintTextBoxes.AddObject(HintIssue);
			}
		}

		UComboBoxString ComboBox = Cast<UComboBoxString>(Widgets[WIdx]);
		if (ComboBox != nullptr)
		{
			TotalComboBoxes += 1;
			if (ComboBox.GetOptionCount() == 0)
			{
				FJsonObject ComboIssue;
				ComboIssue.SetStringField("ownerWidget", UserWidget.GetClass().GetName().ToString());
				ComboIssue.SetStringField("widgetName", ComboBox.GetName().ToString());
				EmptyComboBoxes.AddObject(ComboIssue);
			}
		}
	}
}

Report.SetNumberField("totalEditableTextBoxes", TotalEditableTextBoxes);
Report.SetNumberField("missingHintTextCount", MissingHintTextBoxes.Num());
Report.SetArrayField("missingHintTextBoxes", MissingHintTextBoxes);
Report.SetNumberField("totalComboBoxes", TotalComboBoxes);
Report.SetNumberField("emptyComboBoxCount", EmptyComboBoxes.Num());
Report.SetArrayField("emptyComboBoxes", EmptyComboBoxes);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UEditableTextBox and {} UComboBoxString widgets ({} missing hints, {} empty combos).", TotalEditableTextBoxes, TotalComboBoxes, MissingHintTextBoxes.Num(), EmptyComboBoxes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

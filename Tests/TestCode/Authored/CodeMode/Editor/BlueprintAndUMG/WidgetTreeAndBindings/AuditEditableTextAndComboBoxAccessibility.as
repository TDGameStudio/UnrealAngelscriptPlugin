/**
 * @version v1
 * @summary Audit UEditableTextBox and UComboBoxString widgets in UUserWidget trees for missing hint text and empty option lists.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:UMGTreeAudit
 *
 * audit-editable-text-and-combo-box-accessibility
 */
/**
 * @begin audit-editable-text-and-combo-box-accessibility
 * @summary Inspects UEditableTextBox and UComboBoxString instances across WidgetBlueprint CDOs for missing hint prompts and unpopulated options.
 * @topic CodeMode
 */
TArray<UObject> WidgetCDOs;
AssetRegistry::GetWidgetBlueprintCDOsByParentClass(UUserWidget::StaticClass(), WidgetCDOs);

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
			if (TextBox.HintText.IsEmptyOrWhitespace())
			{
				FJsonObject HintIssue;
				HintIssue.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
				HintIssue.SetStringField("widgetName", TextBox.GetName());
				HintIssue.SetBoolField("isReadOnly", TextBox.IsReadOnly);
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
				ComboIssue.SetStringField("ownerWidget", UserWidget.GetClass().GetName());
				ComboIssue.SetStringField("widgetName", ComboBox.GetName());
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

Log(f"Audited {TotalEditableTextBoxes} UEditableTextBox and {TotalComboBoxes} UComboBoxString widgets ({MissingHintTextBoxes.Num()} missing hints, {EmptyComboBoxes.Num()} empty combos).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

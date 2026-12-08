/**
 * @version v1
 * @summary Audits EditableText and EditableTextBox widgets for unlocalized HintText and console virtual keyboard readiness.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-editable-text-hint-localization
 */
/**
 * @begin check-editable-text-hint-localization
 * @summary Audits EditableText and EditableTextBox widgets for unlocalized HintText and console virtual keyboard readiness.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray Issues;
int32 InputsChecked = 0;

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
		UEditableTextBox InputBox = Cast<UEditableTextBox>(Widgets[w]);
		if (InputBox == nullptr)
		{
			continue;
		}

		InputsChecked++;
		const FText& Hint = InputBox.GetHintText();
		bool bHasHint = !Hint.IsEmpty();
		bool bHintLocalized = !bHasHint || (FTextInspector::IsFromStringTable(Hint) && FTextInspector::ShouldGatherForLocalization(Hint));
		bool bSelectAllDisabled = !InputBox.SelectAllTextWhenFocused;

		if (!bHintLocalized || (bHasHint && Hint.ToString().Contains("Type here")))
		{
			FJsonObject Item;
			Item.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Item.SetStringField("widget", InputBox.GetName());
			Item.SetStringField("hintPreview", Hint.ToString().Left(48));
			Item.SetBoolField("hintLocalized", bHintLocalized);
			Item.SetBoolField("selectAllOnFocusDisabled", bSelectAllDisabled);
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("editableTextBoxesChecked", InputsChecked);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Checked {} EditableTextBox widgets; found {} unlocalized or placeholder hints.", InputsChecked, Issues.Num());
/** @end */

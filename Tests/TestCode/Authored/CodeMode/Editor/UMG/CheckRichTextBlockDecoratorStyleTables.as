/**
 * @version v1
 * @summary Audit URichTextBlock widgets in UWidgetBlueprint::WidgetTree for missing TextStyleSet DataTables, missing Default row styles, and null decorators.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-rich-text-block-decorator-style-tables
 */
/**
 * @begin check-rich-text-block-decorator-style-tables
 * @summary Validates URichTextBlock TextStyleSet DataTables and DecoratorClasses across all WidgetBlueprints under /Game/UI.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray StyleIssues;
int32 TotalRichTextBlocks = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	UWidgetTree Tree = UMGAudit::GetWidgetTree(WidgetBP);
	if (Tree == nullptr)
	{
		continue;
	}

	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);
	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		URichTextBlock RichText = Cast<URichTextBlock>(AllWidgets[WIdx]);
		if (RichText == nullptr)
		{
			continue;
		}

		TotalRichTextBlocks += 1;
		UDataTable StyleSet = RichText.GetTextStyleSet();
		bool bMissingStyleTable = StyleSet == nullptr;
		bool bMissingDefaultRow = false;

		if (StyleSet != nullptr)
		{
			TArray<FName> RowNames = StyleSet.GetRowNames();
			bMissingDefaultRow = !RowNames.Contains(FName("Default"));
		}

		bool bHasNullDecorator = false;
		TArray<TSubclassOf<URichTextBlockDecorator>> Decorators = RichText.DecoratorClasses;
		for (int32 DIdx = 0; DIdx < Decorators.Num(); ++DIdx)
		{
			if (Decorators[DIdx] == nullptr)
			{
				bHasNullDecorator = true;
				break;
			}
		}

		if (bMissingStyleTable || bMissingDefaultRow || bHasNullDecorator)
		{
			FJsonObject Issue;
			Issue.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			Issue.SetStringField("widgetName", RichText.GetName());
			Issue.SetBoolField("missingStyleTable", bMissingStyleTable);
			Issue.SetBoolField("missingDefaultRow", bMissingDefaultRow);
			Issue.SetBoolField("hasNullDecoratorClass", bHasNullDecorator);
			StyleIssues.AddObject(Issue);
		}
	}
}

Report.SetNumberField("totalRichTextBlocks", TotalRichTextBlocks);
Report.SetNumberField("styleIssueCount", StyleIssues.Num());
Report.SetArrayField("styleIssues", StyleIssues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} URichTextBlock widgets ({} style table or decorator issues).", TotalRichTextBlocks, StyleIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

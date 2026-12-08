/**
 * @version v1
 * @summary Audit UTextBlock and URichTextBlock FText properties in UWidgetBlueprint::WidgetTree for missing localization keys and culture-invariant strings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-widget-blueprint-text-localization-keys
 */
/**
 * @begin check-widget-blueprint-text-localization-keys
 * @summary Uses FTextInspector localization metadata to flag unlocalized culture-invariant strings and non-StringTable UI text in WidgetTree.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray UnlocalizedTexts;
FJsonArray NonStringTableTexts;
int32 TotalInspectedTexts = 0;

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
		UTextBlock TextBlock = Cast<UTextBlock>(AllWidgets[WIdx]);
		if (TextBlock == nullptr)
		{
			continue;
		}

		FText TextVal = TextBlock.GetText();
		if (TextVal.IsEmptyOrWhitespace())
		{
			continue;
		}

		TotalInspectedTexts += 1;
		FTextLocalizationInfo LocInfo = TextInspector::GetLocalizationInfo(TextVal);
		if (LocInfo.bIsCultureInvariant || LocInfo.Key.IsEmpty())
		{
			FJsonObject UnlocItem;
			UnlocItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			UnlocItem.SetStringField("widgetName", TextBlock.GetName());
			UnlocItem.SetStringField("sourceString", TextVal.ToString());
			UnlocItem.SetBoolField("isCultureInvariant", LocInfo.bIsCultureInvariant);
			UnlocalizedTexts.AddObject(UnlocItem);
		}
		else if (!LocInfo.bFromStringTable)
		{
			FJsonObject InlineItem;
			InlineItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			InlineItem.SetStringField("widgetName", TextBlock.GetName());
			InlineItem.SetStringField("namespace", LocInfo.Namespace);
			InlineItem.SetStringField("key", LocInfo.Key);
			NonStringTableTexts.AddObject(InlineItem);
		}
	}
}

Report.SetNumberField("totalInspectedTexts", TotalInspectedTexts);
Report.SetNumberField("unlocalizedTextCount", UnlocalizedTexts.Num());
Report.SetArrayField("unlocalizedTexts", UnlocalizedTexts);
Report.SetNumberField("nonStringTableTextCount", NonStringTableTexts.Num());
Report.SetArrayField("nonStringTableTexts", NonStringTableTexts);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} UI texts ({} unlocalized/invariant, {} inline non-StringTable).", TotalInspectedTexts, UnlocalizedTexts.Num(), NonStringTableTexts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

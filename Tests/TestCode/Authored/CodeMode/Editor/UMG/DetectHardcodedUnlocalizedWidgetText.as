/**
 * @version v1
 * @summary Uses FTextInspector to detect hardcoded unlocalized text literals in WidgetBlueprint text widgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * detect-hardcoded-unlocalized-widget-text
 */
/**
 * @begin detect-hardcoded-unlocalized-widget-text
 * @summary Uses FTextInspector to detect hardcoded unlocalized text literals in WidgetBlueprint text widgets.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray UnlocalizedEntries;
int32 InspectedTexts = 0;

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
		UTextBlock Txt = Cast<UTextBlock>(Widgets[w]);
		if (Txt == nullptr)
		{
			continue;
		}

		const FText& Value = Txt.GetText();
		FString RawStr = Value.ToString().TrimStartAndEnd();
		if (RawStr.IsEmpty())
		{
			continue;
		}

		InspectedTexts++;
		bool bFromTable = FTextInspector::IsFromStringTable(Value);
		bool bShouldGather = FTextInspector::ShouldGatherForLocalization(Value);
		FString Key = FTextInspector::GetKey(Value);
		FString Namespace = FTextInspector::GetNamespace(Value);

		if (!bFromTable || !bShouldGather || Key.IsEmpty())
		{
			FJsonObject Item;
			Item.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Item.SetStringField("widget", Txt.GetName());
			Item.SetStringField("textPreview", RawStr.Left(64));
			Item.SetBoolField("isFromStringTable", bFromTable);
			Item.SetBoolField("shouldGatherForLocalization", bShouldGather);
			Item.SetStringField("namespace", Namespace);
			Item.SetStringField("key", Key);
			UnlocalizedEntries.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedTextNodes", InspectedTexts);
Report.SetNumberField("unlocalizedCount", UnlocalizedEntries.Num());
Report.SetArrayField("unlocalizedEntries", UnlocalizedEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Inspected {} widget texts via FTextInspector; flagged {} unlocalized or non-StringTable entries.", InspectedTexts, UnlocalizedEntries.Num());
/** @end */

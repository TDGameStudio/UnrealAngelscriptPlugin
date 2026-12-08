/**
 * @version v1
 * @summary Validates StringTable IDs and keys referenced by UI FText properties against FStringTableRegistry.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * validate-string-table-key-references-in-ui
 */
/**
 * @begin validate-string-table-key-references-in-ui
 * @summary Validates StringTable IDs and keys referenced by UI FText properties against FStringTableRegistry.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray BrokenKeys;
int32 TableBackedTexts = 0;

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
		if (!FTextInspector::IsFromStringTable(Value))
		{
			continue;
		}

		TableBackedTexts++;
		FName TableId = FTextInspector::GetTableId(Value);
		FString Key = FTextInspector::GetKey(Value);
		FString ResolvedSource;
		bool bResolved = TextInspector::TryResolveStringTableEntry(TableId, Key, ResolvedSource);

		if (!bResolved || ResolvedSource.Contains("<MISSING STRING TABLE ENTRY>"))
		{
			FJsonObject Issue;
			Issue.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Issue.SetStringField("widget", Txt.GetName());
			Issue.SetStringField("tableId", TableId.ToString());
			Issue.SetStringField("key", Key);
			BrokenKeys.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("tableBackedTextsChecked", TableBackedTexts);
Report.SetNumberField("brokenKeyCount", BrokenKeys.Num());
Report.SetArrayField("brokenKeys", BrokenKeys);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Validated {} StringTable-backed UI texts; found {} missing or unresolved keys.", TableBackedTexts, BrokenKeys.Num());
/** @end */

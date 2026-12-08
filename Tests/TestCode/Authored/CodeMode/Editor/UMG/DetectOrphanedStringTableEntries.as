/**
 * @version v1
 * @summary Cross-references StringTable keys against UI WidgetBlueprints to identify orphaned dead localization entries.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * detect-orphaned-string-table-entries
 */
/**
 * @begin detect-orphaned-string-table-entries
 * @summary Cross-references StringTable keys against UI WidgetBlueprints to identify orphaned dead localization entries.
 * @topic CodeMode
 */
TSet<FString> ReferencedKeys;
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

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
		if (FTextInspector::IsFromStringTable(Value))
		{
			FString FullKey = FString::Format("{}::{}", FTextInspector::GetTableId(Value), FTextInspector::GetKey(Value));
			ReferencedKeys.Add(FullKey);
		}
	}
}

TArray<FAssetData> StringTables;
IAssetRegistry::GetAssetsByPath(FName("/Game/Localization"), StringTables, true);

FJsonArray OrphanedEntries;
int32 TotalTableEntries = 0;

for (int32 t = 0; t < StringTables.Num(); ++t)
{
	if (StringTables[t].AssetClassPath.GetAssetName() != FName("StringTable"))
	{
		continue;
	}

	FName TableId = StringTables[t].PackageName;
	TArray<FString> AllKeys;
	TextInspector::GetStringTableKeys(TableId, AllKeys);

	for (int32 k = 0; k < AllKeys.Num(); ++k)
	{
		TotalTableEntries++;
		FString Composite = FString::Format("{}::{}", TableId, AllKeys[k]);
		if (!ReferencedKeys.Contains(Composite))
		{
			FJsonObject Orphan;
			Orphan.SetStringField("tableId", TableId.ToString());
			Orphan.SetStringField("key", AllKeys[k]);
			OrphanedEntries.AddObject(Orphan);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalStringTableEntries", TotalTableEntries);
Report.SetNumberField("referencedUIKeys", ReferencedKeys.Num());
Report.SetNumberField("orphanedEntryCount", OrphanedEntries.Num());
Report.SetArrayField("orphanedEntries", OrphanedEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Scanned {} StringTable entries against {} UI references; found {} orphaned keys.", TotalTableEntries, ReferencedKeys.Num(), OrphanedEntries.Num());
/** @end */

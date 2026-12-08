/**
 * @version v1
 * @summary Inspects UDataTable string, text, and name properties via schema-agnostic reflection to flag empty display fields and placeholder tokens.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTables
 * @topic Cap:FPropertyBridge
 *
 * check-data-table-empty-string-and-text-cells
 */
/**
 * @begin check-data-table-empty-string-and-text-cells
 * @summary Walks UDataTable::GetRowMap() text and string properties to detect blank cells, TBD/TODO placeholders, and missing display names.
 * @topic CodeMode
 */
TArray<FAssetData> TableAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("DataTable")), TableAssets);

FJsonArray EmptyCells;
FJsonArray PlaceholderCells;
int32 ScannedTables = 0;
int32 ScannedCells = 0;

for (int32 i = 0; i < TableAssets.Num(); ++i)
{
	UDataTable Table = Cast<UDataTable>(TableAssets[i].GetAsset());
	if (Table == nullptr || Table.GetRowStruct() == nullptr)
	{
		continue;
	}

	ScannedTables++;
	FString TablePath = Table.GetPathName();
	UScriptStruct RowStruct = Table.GetRowStruct();
	TMap<FName, FDataTableRowView> RowMap = Table.GetRowMap();

	for (auto& __Pair : RowMap)
	{
		auto RowName = __Pair.Key;
		auto RowView = __Pair.Value;
		if (!RowView.IsValid())
		{
			continue;
		}

		TArray<FString> FieldNames;
		TArray<FString> FieldValues;
		Reflection::ExtractStringLikeFieldsFromStruct(RowStruct, RowView, FieldNames, FieldValues);

		for (int32 f = 0; f < FieldNames.Num(); ++f)
		{
			ScannedCells++;
			FString Field = FieldNames[f];
			FString Value = FieldValues[f].TrimStartAndEnd();
			FString LowerField = Field.ToLower();
			FString UpperVal = Value.ToUpper();

			bool bIsDisplayField = LowerField.Contains("name") || LowerField.Contains("title") || LowerField.Contains("desc");
			if (bIsDisplayField && (Value.IsEmpty() || Value == "None"))
			{
				FJsonObject EmptyItem;
				EmptyItem.SetStringField("table", TablePath);
				EmptyItem.SetStringField("rowName", RowName.ToString());
				EmptyItem.SetStringField("field", Field);
				EmptyCells.AddObject(EmptyItem);
			}
			else if (UpperVal.Contains("TODO") || UpperVal.Contains("TBD") || UpperVal.Contains("FIXME") || UpperVal.Contains("PLACEHOLDER"))
			{
				FJsonObject PlaceholderItem;
				PlaceholderItem.SetStringField("table", TablePath);
				PlaceholderItem.SetStringField("rowName", RowName.ToString());
				PlaceholderItem.SetStringField("field", Field);
				PlaceholderItem.SetStringField("value", Value);
				PlaceholderCells.AddObject(PlaceholderItem);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", ScannedTables);
Report.SetNumberField("scannedTextCells", ScannedCells);
Report.SetNumberField("emptyDisplayCellCount", EmptyCells.Num());
Report.SetNumberField("placeholderCellCount", PlaceholderCells.Num());
Report.SetArrayField("emptyDisplayCells", EmptyCells);
Report.SetArrayField("placeholderCells", PlaceholderCells);

UE_LOGFMT(LogAngelscript, Log, "DataTable text hygiene: scanned {} cells across {} tables; {} empty display fields, {} placeholder strings.", ScannedCells, ScannedTables, EmptyCells.Num(), PlaceholderCells.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

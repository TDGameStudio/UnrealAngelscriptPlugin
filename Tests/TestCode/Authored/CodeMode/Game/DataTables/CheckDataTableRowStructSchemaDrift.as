/**
 * @version v1
 * @summary Compares UDataTable RowStruct schemas and flags rows that are completely identical to default struct values or use deprecated structs.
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
 * check-data-table-row-struct-schema-drift
 */
/**
 * @begin check-data-table-row-struct-schema-drift
 * @summary Audits UDataTable::GetRowStruct() definitions across tables, counting schema usage and detecting unedited default-initialized rows.
 * @topic CodeMode
 */
TArray<FAssetData> TableAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("DataTable")), TableAssets);

TMap<FString, int32> StructUsageCounts;
FJsonArray DefaultOnlyRows;
FJsonArray LegacyBlueprintStructTables;
int32 ScannedTables = 0;

for (int32 i = 0; i < TableAssets.Num(); ++i)
{
	UDataTable Table = Cast<UDataTable>(TableAssets[i].GetAsset());
	if (Table == nullptr || Table.GetRowStruct() == nullptr)
	{
		continue;
	}

	ScannedTables++;
	UScriptStruct RowStruct = Table.GetRowStruct();
	FString StructPath = RowStruct.GetPathName();

	if (StructUsageCounts.Contains(StructPath))
	{
		StructUsageCounts[StructPath] = StructUsageCounts[StructPath] + 1;
	}
	else
	{
		StructUsageCounts.Add(StructPath, 1);
	}

	if (StructPath.StartsWith("/Game/"))
	{
		FJsonObject BpStructItem;
		BpStructItem.SetStringField("table", Table.GetPathName());
		BpStructItem.SetStringField("userDefinedStruct", StructPath);
		BpStructItem.SetNumberField("rowCount", Table.GetRowNames().Num());
		LegacyBlueprintStructTables.AddObject(BpStructItem);
	}

	TMap<FName, FDataTableRowView> RowMap = Table.GetRowMap();
	for (auto& __Pair : RowMap)
	{
		auto RowName = __Pair.Key;
		auto RowView = __Pair.Value;
		if (!RowView.IsValid())
		{
			continue;
		}

		if (Reflection::IsStructIdenticalToDefault(RowStruct, RowView))
		{
			FJsonObject DefaultRow;
			DefaultRow.SetStringField("table", Table.GetPathName());
			DefaultRow.SetStringField("rowName", RowName.ToString());
			DefaultRow.SetStringField("rowStruct", RowStruct.GetName());
			DefaultOnlyRows.AddObject(DefaultRow);
		}
	}
}

FJsonObject StructHistogram;
for (auto& __Pair : StructUsageCounts)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	StructHistogram.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("scannedTables", ScannedTables);
Report.SetNumberField("uniqueRowStructs", StructUsageCounts.Num());
Report.SetNumberField("userDefinedStructTableCount", LegacyBlueprintStructTables.Num());
Report.SetNumberField("defaultOnlyRowCount", DefaultOnlyRows.Num());
Report.SetObjectField("rowStructUsage", StructHistogram);
Report.SetArrayField("userDefinedStructTables", LegacyBlueprintStructTables);
Report.SetArrayField("defaultOnlyRows", DefaultOnlyRows);

UE_LOGFMT(LogAngelscript, Log, "DataTable schema audit: {} tables across {} RowStructs; {} UserDefinedStruct tables, {} unedited default rows.", ScannedTables, StructUsageCounts.Num(), LegacyBlueprintStructTables.Num(), DefaultOnlyRows.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

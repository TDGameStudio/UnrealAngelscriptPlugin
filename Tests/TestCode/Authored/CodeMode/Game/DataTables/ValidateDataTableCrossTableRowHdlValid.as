/**
 * @version v1
 * @summary Validates every FDataTableRowHandle property across all UDataTable rows to guarantee cross-table foreign-key integrity.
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
 * validate-data-table-cross-table-row-hdl-valid
 */
/**
 * @begin validate-data-table-cross-table-row-hdl-valid
 * @summary Inspects FDataTableRowHandle cells inside UDataTable::GetRowMap() to flag null table targets, empty row names, and missing foreign keys.
 * @topic CodeMode
 */
TArray<FAssetData> TableAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("DataTable")), TableAssets);

FJsonArray BrokenHandles;
int32 ScannedTables = 0;
int32 ScannedHandles = 0;

for (int32 i = 0; i < TableAssets.Num(); ++i)
{
	UDataTable SourceTable = Cast<UDataTable>(TableAssets[i].GetAsset());
	if (SourceTable == nullptr || SourceTable.GetRowStruct() == nullptr)
	{
		continue;
	}

	ScannedTables++;
	FString SourcePath = SourceTable.GetPathName();
	UScriptStruct RowStruct = SourceTable.GetRowStruct();
	TMap<FName, FDataTableRowView> RowMap = SourceTable.GetRowMap();

	for (auto& __Pair : RowMap)
	{
		auto RowName = __Pair.Key;
		auto RowView = __Pair.Value;
		if (!RowView.IsValid())
		{
			continue;
		}

		TArray<FString> HandleFields;
		TArray<FDataTableRowHandle> Handles;
		Reflection::ExtractDataTableRowHandlesFromStruct(RowStruct, RowView, HandleFields, Handles);

		for (int32 h = 0; h < Handles.Num(); ++h)
		{
			FDataTableRowHandle Handle = Handles[h];
			if (Handle.DataTable == nullptr && Handle.RowName == NAME_None)
			{
				continue;
			}

			ScannedHandles++;
			if (Handle.DataTable == nullptr)
			{
				FJsonObject NullTable;
				NullTable.SetStringField("sourceTable", SourcePath);
				NullTable.SetStringField("sourceRow", RowName.ToString());
				NullTable.SetStringField("field", HandleFields[h]);
				NullTable.SetStringField("targetRow", Handle.RowName.ToString());
				NullTable.SetStringField("reason", "NullTargetDataTable");
				BrokenHandles.AddObject(NullTable);
				continue;
			}

			TMap<FName, FDataTableRowView> TargetRowMap = Handle.DataTable.GetRowMap();
			if (!TargetRowMap.Contains(Handle.RowName))
			{
				FJsonObject MissingRow;
				MissingRow.SetStringField("sourceTable", SourcePath);
				MissingRow.SetStringField("sourceRow", RowName.ToString());
				MissingRow.SetStringField("field", HandleFields[h]);
				MissingRow.SetStringField("targetTable", Handle.DataTable.GetPathName());
				MissingRow.SetStringField("targetRow", Handle.RowName.ToString());
				MissingRow.SetStringField("reason", "TargetRowNotFound");
				BrokenHandles.AddObject(MissingRow);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", ScannedTables);
Report.SetNumberField("scannedRowHandles", ScannedHandles);
Report.SetNumberField("brokenHandleCount", BrokenHandles.Num());
Report.SetArrayField("brokenHandles", BrokenHandles);

if (BrokenHandles.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Cross-table integrity audit found {} broken FDataTableRowHandle references out of {} checked.", BrokenHandles.Num(), ScannedHandles);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Cross-table integrity audit verified {} FDataTableRowHandle references across {} tables.", ScannedHandles, ScannedTables);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

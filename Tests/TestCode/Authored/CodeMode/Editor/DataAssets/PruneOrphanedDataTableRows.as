/**
 * @version v1
 * @summary Prunes deprecated or scratch rows from project UDataTables using FDataTableEditorUtils::RemoveRow while preserving referenced tables.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTableAuthoring
 *
 * prune-orphaned-data-table-rows
 */
/**
 * @begin prune-orphaned-data-table-rows
 * @summary Removes rows prefixed with TEST_ or DEPRECATED_ from UDataTables under /Game/Data and logs per-table deletion counts.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Data"), Assets, true);

FJsonArray ModifiedTables;
int32 ScannedTables = 0;
int32 TotalRemovedRows = 0;
int32 ProtectedTablesSkipped = 0;

FScopedTransaction Transaction(FText::FromString("Prune Deprecated DataTable Rows"));

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("DataTable"))
	{
		continue;
	}

	UDataTable Table = Cast<UDataTable>(Asset.GetAsset());
	if (Table == nullptr)
	{
		continue;
	}

	ScannedTables += 1;

	TArray<FName> RowNames = Table.GetRowNames();
	TArray<FName> RowsToDelete;
	for (int32 RIdx = 0; RIdx < RowNames.Num(); ++RIdx)
	{
		FString RowStr = RowNames[RIdx].ToString();
		if (RowStr.StartsWith("TEST_") || RowStr.StartsWith("DEPRECATED_"))
		{
			RowsToDelete.Add(RowNames[RIdx]);
		}
	}

	if (RowsToDelete.Num() == 0)
	{
		continue;
	}

	if (RowsToDelete.Num() == RowNames.Num())
	{
		ProtectedTablesSkipped += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Skipped {} because pruning would remove all {} rows.", Table.GetPathName(), RowNames.Num());
		continue;
	}

	FDataTableEditorUtils::BroadcastPreChange(Table, EDataTableChangeInfo::RowList);
	Table.Modify();

	FJsonArray RemovedList;
	for (int32 DIdx = 0; DIdx < RowsToDelete.Num(); ++DIdx)
	{
		if (FDataTableEditorUtils::RemoveRow(Table, RowsToDelete[DIdx]))
		{
			RemovedList.AddString(RowsToDelete[DIdx].ToString());
			TotalRemovedRows += 1;
		}
	}

	FDataTableEditorUtils::BroadcastPostChange(Table, EDataTableChangeInfo::RowList);
	if (RemovedList.Num() > 0)
	{
		Table.MarkPackageDirty();

		FJsonObject TableEntry;
		TableEntry.SetStringField("tablePath", Table.GetPathName());
		TableEntry.SetNumberField("removedCount", RemovedList.Num());
		TableEntry.SetNumberField("remainingRows", Table.GetRowNames().Num());
		TableEntry.SetArrayField("removedRows", RemovedList);
		ModifiedTables.AddObject(TableEntry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", ScannedTables);
Report.SetNumberField("modifiedTableCount", ModifiedTables.Num());
Report.SetNumberField("totalRemovedRows", TotalRemovedRows);
Report.SetNumberField("protectedTablesSkipped", ProtectedTablesSkipped);
Report.SetArrayField("modifiedTables", ModifiedTables);

UE_LOGFMT(LogAngelscript, Log, "Pruned {} deprecated rows across {} of {} DataTables.", TotalRemovedRows, ModifiedTables.Num(), ScannedTables);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

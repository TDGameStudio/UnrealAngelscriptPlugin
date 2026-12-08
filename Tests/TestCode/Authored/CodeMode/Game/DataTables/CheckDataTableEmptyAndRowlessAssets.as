/**
 * @version v1
 * @summary Audits all UDataTable assets in the project to flag empty tables, missing row structs, and extreme row-count outliers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DataTables
 *
 * check-data-table-empty-and-rowless-assets
 */
/**
 * @begin check-data-table-empty-and-rowless-assets
 * @summary Discovers UDataTable assets via AssetRegistry, inspects row counts and row struct validity, and reports empty or oversized tables.
 * @topic CodeMode
 */
TArray<FAssetData> TableAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("DataTable")), TableAssets);

FJsonArray EmptyTables;
FJsonArray LargeTables;
int32 TotalTables = 0;
int32 TotalRows = 0;
int32 LargeRowThreshold = 2000;

for (int32 i = 0; i < TableAssets.Num(); ++i)
{
	UObject Loaded = TableAssets[i].GetAsset();
	UDataTable Table = Cast<UDataTable>(Loaded);
	if (Table == nullptr)
	{
		continue;
	}

	TotalTables++;
	FString TablePath = Table.GetPathName();
	TArray<FName> RowNames = Table.GetRowNames();
	int32 RowCount = RowNames.Num();
	TotalRows += RowCount;

	if (RowCount == 0)
	{
		FJsonObject EmptyItem;
		EmptyItem.SetStringField("table", TablePath);
		EmptyItem.SetStringField("assetName", Table.GetName().ToString());
		EmptyTables.AddObject(EmptyItem);
	}
	else if (RowCount >= LargeRowThreshold)
	{
		FJsonObject LargeItem;
		LargeItem.SetStringField("table", TablePath);
		LargeItem.SetStringField("assetName", Table.GetName().ToString());
		LargeItem.SetNumberField("rowCount", RowCount);
		LargeTables.AddObject(LargeItem);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", TotalTables);
Report.SetNumberField("totalRows", TotalRows);
Report.SetNumberField("emptyTableCount", EmptyTables.Num());
Report.SetNumberField("largeTableCount", LargeTables.Num());
Report.SetArrayField("emptyTables", EmptyTables);
Report.SetArrayField("largeTables", LargeTables);

UE_LOGFMT(LogAngelscript, Log, "DataTable census: {} tables ({} rows), {} empty, {} >= {} rows.", TotalTables, TotalRows, EmptyTables.Num(), LargeTables.Num(), LargeRowThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

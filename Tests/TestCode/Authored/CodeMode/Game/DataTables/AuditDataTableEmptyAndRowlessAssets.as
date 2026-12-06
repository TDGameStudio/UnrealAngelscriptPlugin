/**
 * @version v1
 * @summary Audits all UDataTable assets in the project to flag empty tables, missing row structs, and extreme row-count outliers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:DataTables
 *
 * audit-datatable-empty-and-rowless-assets
 */
/**
 * @begin audit-datatable-empty-and-rowless-assets
 * @summary Discovers UDataTable assets via AssetRegistry, inspects row counts and row struct validity, and reports empty or oversized tables.
 * @topic CodeMode
 */
TArray<FAssetData> TableAssets;
AssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"DataTable"), TableAssets);

FJsonArray EmptyTables;
FJsonArray MissingStructTables;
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

	if (Table.RowStruct == nullptr)
	{
		FJsonObject Item;
		Item.SetStringField("table", TablePath);
		Item.SetNumberField("rowCount", RowCount);
		MissingStructTables.AddObject(Item);
	}

	if (RowCount == 0)
	{
		FJsonObject EmptyItem;
		EmptyItem.SetStringField("table", TablePath);
		EmptyItem.SetStringField("rowStruct", Table.RowStruct != nullptr ? Table.RowStruct.GetName() : "None");
		EmptyTables.AddObject(EmptyItem);
	}
	else if (RowCount >= LargeRowThreshold)
	{
		FJsonObject LargeItem;
		LargeItem.SetStringField("table", TablePath);
		LargeItem.SetStringField("rowStruct", Table.RowStruct != nullptr ? Table.RowStruct.GetName() : "None");
		LargeItem.SetNumberField("rowCount", RowCount);
		LargeTables.AddObject(LargeItem);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", TotalTables);
Report.SetNumberField("totalRows", TotalRows);
Report.SetNumberField("emptyTableCount", EmptyTables.Num());
Report.SetNumberField("missingStructCount", MissingStructTables.Num());
Report.SetNumberField("largeTableCount", LargeTables.Num());
Report.SetArrayField("emptyTables", EmptyTables);
Report.SetArrayField("missingStructTables", MissingStructTables);
Report.SetArrayField("largeTables", LargeTables);

Log(f"DataTable census: {TotalTables} tables ({TotalRows} rows), {EmptyTables.Num()} empty, {MissingStructTables.Num()} missing RowStruct, {LargeTables.Num()} >= {LargeRowThreshold} rows.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

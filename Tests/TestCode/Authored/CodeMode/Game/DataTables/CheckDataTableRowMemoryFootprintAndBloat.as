/**
 * @version v1
 * @summary Estimates runtime memory footprint of loaded UDataTable assets using RowStruct size and dynamic container allocations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTables
 *
 * check-data-table-row-memory-footprint-and-bloat
 */
/**
 * @begin check-data-table-row-memory-footprint-and-bloat
 * @summary Computes per-table struct byte sizes and total resident memory across UDataTable assets to flag bloated runtime tables.
 * @topic CodeMode
 */
TArray<FAssetData> TableAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("DataTable")), TableAssets);

FJsonArray BloatedTables;
int32 ScannedTables = 0;
int64 TotalEstimatedBytes = 0;
int64 BloatThresholdBytes = 262144;

for (int32 i = 0; i < TableAssets.Num(); ++i)
{
	UDataTable Table = Cast<UDataTable>(TableAssets[i].GetAsset());
	if (Table == nullptr || Table.GetRowStruct() == nullptr)
	{
		continue;
	}

	ScannedTables++;
	UScriptStruct RowStruct = Table.GetRowStruct();
	int32 StructSize = RowStruct.GetStructureSize();
	int32 RowCount = Table.GetRowMap().Num();
	int64 ResourceBytes = Table.GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal);
	int64 InlineBytes = int64(StructSize) * int64(RowCount);
	int64 EffectiveBytes = ResourceBytes > InlineBytes ? ResourceBytes : InlineBytes;
	TotalEstimatedBytes += EffectiveBytes;

	if (EffectiveBytes >= BloatThresholdBytes)
	{
		FJsonObject Heavy;
		Heavy.SetStringField("table", Table.GetPathName());
		Heavy.SetStringField("rowStruct", RowStruct.GetName());
		Heavy.SetNumberField("rowCount", RowCount);
		Heavy.SetNumberField("structSizeBytes", StructSize);
		Heavy.SetNumberField("estimatedTotalBytes", EffectiveBytes);
		BloatedTables.AddObject(Heavy);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", ScannedTables);
Report.SetNumberField("totalEstimatedBytes", TotalEstimatedBytes);
Report.SetNumberField("bloatThresholdBytes", BloatThresholdBytes);
Report.SetNumberField("bloatedTableCount", BloatedTables.Num());
Report.SetArrayField("bloatedTables", BloatedTables);

UE_LOGFMT(LogAngelscript, Log, "DataTable memory audit: {} tables totaling {} KB; {} tables exceed {} KB.", ScannedTables, TotalEstimatedBytes / 1024, BloatedTables.Num(), BloatThresholdBytes / 1024);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

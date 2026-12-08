/**
 * @version v1
 * @summary Audits World Partition runtime spatial hash grids for excessive loading ranges, undersized cells, and active cell count overruns.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-world-part-runtime-grid-loading-ranges
 */
/**
 * @begin check-world-part-runtime-grid-loading-ranges
 * @summary Inspects UWorldPartitionRuntimeSpatialHash grid metrics via WorldPartitionRuntimeDebug to catch grids exceeding active cell budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for World Partition runtime grid audit.");
}

const int32 MaxActiveCellsPerGrid = 64;
const float32 MaxLoadingRangeCm = 100000.0f;

TArray<FString> GridNames;
TArray<int32> CellSizesCm;
TArray<float32> LoadingRangesCm;
TArray<int32> ActiveCellCounts;
WorldPartitionRuntimeDebug::GetSpatialHashGridStats(World, GridNames, CellSizesCm, LoadingRangesCm, ActiveCellCounts);

int32 OverBudgetGrids = 0;
FJsonArray GridSummaries;

for (int32 Idx = 0; Idx < GridNames.Num(); ++Idx)
{
	bool bTooManyCells = ActiveCellCounts[Idx] > MaxActiveCellsPerGrid;
	bool bHugeRange = LoadingRangesCm[Idx] > MaxLoadingRangeCm;
	bool bOverBudget = bTooManyCells || bHugeRange;
	if (bOverBudget)
	{
		OverBudgetGrids += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("gridName", GridNames[Idx]);
	Entry.SetNumberField("cellSizeCm", CellSizesCm[Idx]);
	Entry.SetNumberField("loadingRangeCm", LoadingRangesCm[Idx]);
	Entry.SetNumberField("activeCellCount", ActiveCellCounts[Idx]);
	Entry.SetBoolField("overBudget", bOverBudget);
	GridSummaries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("runtimeGridCount", GridNames.Num());
Report.SetNumberField("maxActiveCellsPerGrid", MaxActiveCellsPerGrid);
Report.SetNumberField("overBudgetGrids", OverBudgetGrids);
Report.SetArrayField("grids", GridSummaries);

UE_LOGFMT(LogAngelscript, Log, "World Partition runtime grid audit: {} of {} spatial hash grids exceeded active cell or loading range budgets.", OverBudgetGrids, GridNames.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

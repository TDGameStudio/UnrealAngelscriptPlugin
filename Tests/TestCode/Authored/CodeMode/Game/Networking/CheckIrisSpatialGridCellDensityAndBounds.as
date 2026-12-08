/**
 * @version v1
 * @summary Inspect Iris UNetObjectGridFilter spatial cell density, world bounds coverage, and overcrowded grid cells.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-iris-spatial-grid-cell-density-and-bounds
 */
/**
 * @begin check-iris-spatial-grid-cell-density-and-bounds
 * @summary Query Iris UNetObjectGridFilter cell occupancy stats to find spatial grid hotspots and out-of-bounds actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris spatial grid density audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
if (RepSystem == nullptr)
{
	Throw("Iris UReplicationSystem is not active on this UNetDriver.");
}

const int32 OvercrowdedCellThreshold = 64;
TArray<FIrisSpatialCellStat> GridCells = IrisDebug::GetSpatialGridCellStats(RepSystem);

int32 TotalGridObjects = 0;
int32 OutOfBoundsCount = 0;
int32 MaxObjectsInCell = 0;
FJsonArray HotspotCells;

for (int32 CellIdx = 0; CellIdx < GridCells.Num(); ++CellIdx)
{
	FIrisSpatialCellStat Cell = GridCells[CellIdx];
	TotalGridObjects += Cell.ObjectCount;
	if (Cell.ObjectCount > MaxObjectsInCell)
	{
		MaxObjectsInCell = Cell.ObjectCount;
	}
	if (Cell.bIsOutOfWorldBounds)
	{
		OutOfBoundsCount += Cell.ObjectCount;
	}

	if (Cell.ObjectCount >= OvercrowdedCellThreshold || Cell.bIsOutOfWorldBounds)
	{
		FJsonObject CellEntry;
		CellEntry.SetNumberField("cellX", Cell.CellX);
		CellEntry.SetNumberField("cellY", Cell.CellY);
		CellEntry.SetNumberField("objectCount", Cell.ObjectCount);
		CellEntry.SetNumberField("cullDistance", Cell.CellCullDistance);
		CellEntry.SetBoolField("outOfBounds", Cell.bIsOutOfWorldBounds);
		HotspotCells.AddObject(CellEntry);
	}
}

FJsonObject Report;
Report.SetNumberField("activeGridCells", GridCells.Num());
Report.SetNumberField("totalGridObjects", TotalGridObjects);
Report.SetNumberField("maxObjectsInSingleCell", MaxObjectsInCell);
Report.SetNumberField("outOfBoundsObjectCount", OutOfBoundsCount);
Report.SetNumberField("hotspotCellCount", HotspotCells.Num());
Report.SetArrayField("hotspotCells", HotspotCells);

UE_LOGFMT(LogAngelscript, Log, "Iris spatial grid: {} active cells, {} objects, max={}/cell, {} hotspots, {} out-of-bounds.", GridCells.Num(), TotalGridObjects, MaxObjectsInCell, HotspotCells.Num(), OutOfBoundsCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

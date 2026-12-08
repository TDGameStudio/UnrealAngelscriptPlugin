/**
 * @version v1
 * @summary Audits USmartObjectSubsystem spatial partition cell densities to detect hotspot clusters slowing FindSmartObjects queries.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SmartObjects
 *
 * check-smart-object-spatial-query-density
 */
/**
 * @begin check-smart-object-spatial-query-density
 * @summary Inspects SmartObject hash-grid or octree cell counts and flags overcrowded cells exceeding query density budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for SmartObject spatial query density audit.");
}

USmartObjectSubsystem SOSubsystem = SmartObjectDebug::GetSubsystem(World);
if (SOSubsystem == nullptr)
{
	Throw("USmartObjectSubsystem is not active in the current world.");
}

TArray<FSmartObjectSpatialCellInfo> Cells;
SmartObjectDebug::GetSpatialPartitionCells(SOSubsystem, Cells);

const int32 MaxObjectsPerCell = 32;
int32 PeakCellObjects = 0;
FJsonArray DenseCells;

for (int32 Index = 0; Index < Cells.Num(); ++Index)
{
	FSmartObjectSpatialCellInfo Cell = Cells[Index];
	if (Cell.ObjectCount > PeakCellObjects)
	{
		PeakCellObjects = Cell.ObjectCount;
	}

	if (Cell.ObjectCount > MaxObjectsPerCell)
	{
		FJsonObject Item;
		Item.SetStringField("cellCoord", Cell.CellCoordLabel);
		Item.SetNumberField("objectCount", Cell.ObjectCount);
		Item.SetNumberField("slotCount", Cell.TotalSlotCount);
		Item.SetNumberField("centerX", Cell.WorldCenter.X);
		Item.SetNumberField("centerY", Cell.WorldCenter.Y);
		Item.SetNumberField("centerZ", Cell.WorldCenter.Z);
		DenseCells.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "SmartObject spatial cell {} contains {} objects ({} slots).", Cell.CellCoordLabel, Cell.ObjectCount, Cell.TotalSlotCount);
	}
}

FJsonObject Report;
Report.SetNumberField("occupiedCellCount", Cells.Num());
Report.SetNumberField("peakObjectsPerCell", PeakCellObjects);
Report.SetNumberField("denseCellCount", DenseCells.Num());
Report.SetArrayField("denseCells", DenseCells);

UE_LOGFMT(LogAngelscript, Log, "SmartObject spatial density audit: {} cells, peak={}/cell, {} over budget.", Cells.Num(), PeakCellObjects, DenseCells.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

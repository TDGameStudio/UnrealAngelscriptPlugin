/**
 * @version v1
 * @summary Audits World Partition grid cells for actor density hotspots and oversized spatially-loaded actor descriptors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:WorldPartitionStreaming
 *
 * query-world-partition-cell-density
 */
/**
 * @begin query-world-partition-cell-density
 * @summary Queries WorldPartitionAudit cell actor counts and flags grid cells exceeding the density budget alongside non-spatially-loaded actor totals.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for World Partition cell density audit.");
}

const int32 MaxActorsPerCell = 150;
TMap<FString, int32> CellActorCounts;
int32 TotalDescriptors = 0;
int32 NonSpatiallyLoadedCount = 0;

WorldPartitionAudit::ForEachCellActor(World, CellActorCounts, TotalDescriptors, NonSpatiallyLoadedCount);

int32 HotspotCellCount = 0;
int32 PeakCellActors = 0;
FString PeakCellName = "";
FJsonArray HotspotCells;

TArray<FString> CellActorCountsKeys;
CellActorCounts.GetKeys(CellActorCountsKeys);
for (int32 KeyIdx = 0; KeyIdx < CellActorCountsKeys.Num(); ++KeyIdx)
{
	FString Key = CellActorCountsKeys[KeyIdx];
	int32 Value = CellActorCounts[Key];
	int32 Count = Value;
	if (Count > PeakCellActors)
	{
		PeakCellActors = Count;
		PeakCellName = Key;
	}

	if (Count > MaxActorsPerCell)
	{
		HotspotCellCount += 1;
		FJsonObject CellObj;
		CellObj.SetStringField("cellName", Key);
		CellObj.SetNumberField("actorCount", Count);
		HotspotCells.AddObject(CellObj);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalActorDescriptors", TotalDescriptors);
Report.SetNumberField("nonSpatiallyLoadedCount", NonSpatiallyLoadedCount);
Report.SetNumberField("uniqueCellCount", CellActorCounts.Num());
Report.SetNumberField("cellBudget", MaxActorsPerCell);
Report.SetNumberField("hotspotCellCount", HotspotCellCount);
Report.SetNumberField("peakCellActors", PeakCellActors);
Report.SetStringField("peakCellName", PeakCellName);
Report.SetArrayField("hotspotCells", HotspotCells);

UE_LOGFMT(LogAngelscript, Log, "World Partition density audit: {} cells exceed {} actors (peak={} in {}).", HotspotCellCount, MaxActorsPerCell, PeakCellActors, PeakCellName);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

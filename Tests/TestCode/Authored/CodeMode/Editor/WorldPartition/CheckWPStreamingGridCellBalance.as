/**
 * @version v1
 * @summary Buckets spatially loaded World Partition actors into streaming grid cells to detect overloaded hotspot cells.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-wp-streaming-grid-cell-balance
 */
/**
 * @begin check-wp-streaming-grid-cell-balance
 * @summary Maps FWorldPartitionActorDesc centers into 128m spatial hash cells and flags cells exceeding the per-cell actor density budget.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition cell balance audit.");
}

const float64 GridCellSizeCm = 12800.0;
const int32 MaxActorsPerCell = 350;

TArray<FWorldPartitionActorDesc> ActorDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(ActorDescs);

TMap<FString, int32> ActorsPerCell;
int32 SpatialActorsCount = 0;

for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FWorldPartitionActorDesc Desc = ActorDescs[Index];
	if (!Desc.bIsSpatiallyLoaded)
	{
		continue;
	}

	SpatialActorsCount += 1;
	FVector Center = Desc.Bounds.GetCenter();
	int32 CellX = FMath::FloorToInt(Center.X / GridCellSizeCm);
	int32 CellY = FMath::FloorToInt(Center.Y / GridCellSizeCm);
	FString CellKey = FString::Format("{}_{}_{}", Desc.RuntimeGrid, CellX, CellY);

	int32 CurrentCount = 0;
	ActorsPerCell.Find(CellKey, CurrentCount);
	ActorsPerCell.Add(CellKey, CurrentCount + 1);
}

int32 PeakCellActors = 0;
FJsonArray HotspotCells;
for (auto& __Pair : ActorsPerCell)
{
	auto CellKey = __Pair.Key;
	auto ActorCount = __Pair.Value;
	if (ActorCount > PeakCellActors)
	{
		PeakCellActors = ActorCount;
	}
	if (ActorCount > MaxActorsPerCell)
	{
		FJsonObject Entry;
		Entry.SetStringField("cellKey", CellKey);
		Entry.SetNumberField("actorCount", ActorCount);
		HotspotCells.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("gridCellSizeCm", GridCellSizeCm);
Report.SetNumberField("maxActorsPerCell", MaxActorsPerCell);
Report.SetNumberField("spatialActorsBucketed", SpatialActorsCount);
Report.SetNumberField("occupiedCellCount", ActorsPerCell.Num());
Report.SetNumberField("peakCellActors", PeakCellActors);
Report.SetNumberField("hotspotCellCount", HotspotCells.Num());
Report.SetArrayField("hotspotCells", HotspotCells);

if (HotspotCells.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} World Partition cells exceeding {} actors (peak {}).", HotspotCells.Num(), MaxActorsPerCell, PeakCellActors);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Bucketed {} actors across {} cells; peak cell density is {}.", SpatialActorsCount, ActorsPerCell.Num(), PeakCellActors);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Buckets World Partition actor descriptors into a 2D spatial grid heatmap to detect over-dense streaming cells.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-world-partition-spatial-grid-density-heatmap
 */
/**
 * @begin audit-world-partition-spatial-grid-density-heatmap
 * @summary Quantizes actor descriptor bounds centers into 256-meter grid cells and flags hotspot cells exceeding the per-cell actor budget.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for spatial grid heatmap audit.");
}

const float64 CellSizeCm = 25600.0;
const int32 HotCellThreshold = 250;

TArray<FActorDesc> AllDescs;
bool bQueried = UWorldPartitionBlueprintLibrary::GetActorDescs(AllDescs);

TMap<FString, int32> CellCounts;
int32 MaxCellCount = 0;
FString HottestCellKey = "None";

for (int32 Index = 0; Index < AllDescs.Num(); ++Index)
{
	FActorDesc Desc = AllDescs[Index];
	if (!Desc.bIsSpatiallyLoaded)
	{
		continue;
	}

	FVector Center = Desc.Bounds.GetCenter();
	int32 CellX = Math::FloorToInt(Center.X / CellSizeCm);
	int32 CellY = Math::FloorToInt(Center.Y / CellSizeCm);
	FString CellKey = f"({CellX},{CellY})";

	int32 CurrentCount = 0;
	CellCounts.Find(CellKey, CurrentCount);
	CurrentCount += 1;
	CellCounts.Add(CellKey, CurrentCount);

	if (CurrentCount > MaxCellCount)
	{
		MaxCellCount = CurrentCount;
		HottestCellKey = CellKey;
	}
}

FJsonArray HotCells;
for (auto MapKey, auto MapValue : CellCounts)
{
	if (MapValue >= HotCellThreshold)
	{
		FJsonObject CellObj;
		CellObj.SetStringField("cellCoord", MapKey);
		CellObj.SetNumberField("actorCount", MapValue);
		HotCells.AddObject(CellObj);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetBoolField("querySucceeded", bQueried);
Report.SetNumberField("cellSizeCm", CellSizeCm);
Report.SetNumberField("hotCellThreshold", HotCellThreshold);
Report.SetNumberField("populatedCellCount", CellCounts.Num());
Report.SetNumberField("maxCellActorCount", MaxCellCount);
Report.SetStringField("hottestCell", HottestCellKey);
Report.SetArrayField("hotCells", HotCells);

if (HotCells.Num() > 0)
{
	Warning(f"Detected {HotCells.Num()} over-dense World Partition cells; peak cell {HottestCellKey} has {MaxCellCount} actors.");
}
else
{
	Log(f"Spatial grid heatmap checked {CellCounts.Num()} cells; peak cell {HottestCellKey} has {MaxCellCount} actors.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

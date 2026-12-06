/**
 * @version v1
 * @summary Audits World Partition runtime spatial hash grid definitions and flags actors assigned to nonexistent RuntimeGrid names.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-wp-runtime-grid-cell-size-config
 */
/**
 * @begin check-wp-runtime-grid-cell-size-config
 * @summary Validates FSpatialHashRuntimeGrid cell sizes, loading ranges, and actor RuntimeGrid assignments against the active UWorldPartition.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for World Partition runtime grid configuration audit.");
}

UWorldPartition WorldPartition = World.GetWorldPartition();
if (WorldPartition == nullptr)
{
	Throw("Active world does not have World Partition enabled.");
}

TArray<FSpatialHashRuntimeGrid> Grids;
WorldPartition.GetRuntimeGrids(Grids);

TMap<FName, bool> ValidGridNames;
FJsonArray GridConfigIssues;

for (int32 GridIdx = 0; GridIdx < Grids.Num(); ++GridIdx)
{
	FSpatialHashRuntimeGrid Grid = Grids[GridIdx];
	ValidGridNames.Add(Grid.GridName, true);

	bool bInvalidCellSize = Grid.CellSize < 3200 || Grid.CellSize > 204800;
	bool bInvalidLoadingRange = Grid.LoadingRange < float64(Grid.CellSize);

	if (bInvalidCellSize || bInvalidLoadingRange)
	{
		FJsonObject Issue;
		Issue.SetStringField("gridName", f"{Grid.GridName}");
		Issue.SetNumberField("cellSize", Grid.CellSize);
		Issue.SetNumberField("loadingRange", Grid.LoadingRange);
		Issue.SetNumberField("priority", Grid.Priority);
		Issue.SetBoolField("invalidCellSize", bInvalidCellSize);
		Issue.SetBoolField("loadingRangeSmallerThanCell", bInvalidLoadingRange);
		GridConfigIssues.AddObject(Issue);
	}
}

TArray<FWorldPartitionActorDesc> ActorDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(ActorDescs);

FJsonArray InvalidActorGrids;
for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FWorldPartitionActorDesc Desc = ActorDescs[Index];
	if (!Desc.bIsSpatiallyLoaded || Desc.RuntimeGrid == NAME_None)
	{
		continue;
	}

	bool bExists = false;
	if (!ValidGridNames.Find(Desc.RuntimeGrid, bExists))
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", f"{Desc.ActorLabel}");
		Entry.SetStringField("unknownRuntimeGrid", f"{Desc.RuntimeGrid}");
		Entry.SetStringField("actorPackage", f"{Desc.ActorPackage}");
		InvalidActorGrids.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("runtimeGridCount", Grids.Num());
Report.SetNumberField("gridConfigIssueCount", GridConfigIssues.Num());
Report.SetNumberField("invalidActorGridCount", InvalidActorGrids.Num());
Report.SetArrayField("gridConfigIssues", GridConfigIssues);
Report.SetArrayField("invalidActorGrids", InvalidActorGrids);

if (GridConfigIssues.Num() > 0 || InvalidActorGrids.Num() > 0)
{
	Warning(f"Found {GridConfigIssues.Num()} runtime grid config errors and {InvalidActorGrids.Num()} actors referencing unknown RuntimeGrid names.");
}
else
{
	Log(f"Validated {Grids.Num()} World Partition runtime grids and {ActorDescs.Num()} actor grid assignments.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

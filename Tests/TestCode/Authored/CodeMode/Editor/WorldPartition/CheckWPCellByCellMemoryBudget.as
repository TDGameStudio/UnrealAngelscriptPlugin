/**
 * @version v1
 * @summary Audits per-cell World Partition streaming memory budgets by aggregating actor counts and asset references cell by cell.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:WorldPartitionStreaming
 *
 * check-wp-cell-by-cell-memory-budget
 */
/**
 * @begin check-wp-cell-by-cell-memory-budget
 * @summary Calls WorldPartitionAudit::ForEachCellActor to group actors by streaming cell name and flag cells exceeding actor count or estimated streaming memory thresholds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for cell-by-cell streaming memory audit.");
}

TArray<FJsonObject> CellRecords;
WorldPartitionAudit::ForEachCellActor(World, CellRecords);

TMap<FString, int32> CellActorCounts;
TMap<FString, float64> CellMemoryMB;

for (int32 Index = 0; Index < CellRecords.Num(); ++Index)
{
	FJsonObject Record = CellRecords[Index];
	FString CellName = Record.GetStringField("cellName");
	float64 EstAssetMB = Record.GetNumberField("estimatedAssetMB");

	int32 PrevActors = 0;
	CellActorCounts.Find(CellName, PrevActors);
	CellActorCounts.Add(CellName, PrevActors + 1);

	float64 PrevMB = 0.0;
	CellMemoryMB.Find(CellName, PrevMB);
	CellMemoryMB.Add(CellName, PrevMB + EstAssetMB);
}

const float64 MaxCellMemoryMB = 64.0;
const int32 MaxCellActors = 300;
FJsonArray OverBudgetCells;

for (auto MapKey, auto MapValue : CellMemoryMB)
{
	int32 ActorCount = 0;
	CellActorCounts.Find(MapKey, ActorCount);
	if (MapValue > MaxCellMemoryMB || ActorCount > MaxCellActors)
	{
		FJsonObject CellIssue;
		CellIssue.SetStringField("cellName", MapKey);
		CellIssue.SetNumberField("actorCount", ActorCount);
		CellIssue.SetNumberField("estimatedMemoryMB", MapValue);
		OverBudgetCells.AddObject(CellIssue);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("totalCellsAnalyzed", CellMemoryMB.Num());
Report.SetNumberField("maxCellMemoryBudgetMB", MaxCellMemoryMB);
Report.SetNumberField("maxCellActorBudget", MaxCellActors);
Report.SetNumberField("overBudgetCellCount", OverBudgetCells.Num());
Report.SetArrayField("overBudgetCells", OverBudgetCells);

if (OverBudgetCells.Num() > 0)
{
	Warning(f"Found {OverBudgetCells.Num()} World Partition cells exceeding memory or actor count budgets.");
}
else
{
	Log(f"All {CellMemoryMB.Num()} World Partition cells are within streaming budget.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

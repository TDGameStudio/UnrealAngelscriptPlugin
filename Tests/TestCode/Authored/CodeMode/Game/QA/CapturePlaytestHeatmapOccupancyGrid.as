/**
 * @version v1
 * @summary Quantize active pawns and characters into a 2D spatial heatmap grid to identify playtest density hotspots and export JSON occupancy telemetry.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:TelemetryProbe
 *
 * capture-playtest-heatmap-occupancy-grid
 */
/**
 * @begin capture-playtest-heatmap-occupancy-grid
 * @summary Buckets live APawn positions into coarse 2D world cells using flat parallel arrays and exports occupancy hotspot telemetry as JSON.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for playtest heatmap occupancy capture.");
}

const double CellSizeCm = 1000.0;
TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

TMap<FString, int32> CellCounts;
TArray<FString> CellKeys;
TArray<int32> CellXCoords;
TArray<int32> CellYCoords;

for (int32 Idx = 0; Idx < Pawns.Num(); ++Idx)
{
	APawn Pawn = Pawns[Idx];
	if (Pawn == nullptr)
	{
		continue;
	}

	FVector Loc = Pawn.GetActorLocation();
	int32 CellX = FMath::FloorToInt(Loc.X / CellSizeCm);
	int32 CellY = FMath::FloorToInt(Loc.Y / CellSizeCm);
	FString Key = FString::Format("{}:{}", CellX, CellY);

	int32 CurrentCount = 0;
	if (CellCounts.Find(Key, CurrentCount))
	{
		CellCounts.Add(Key, CurrentCount + 1);
	}
	else
	{
		CellCounts.Add(Key, 1);
		CellKeys.Add(Key);
		CellXCoords.Add(CellX);
		CellYCoords.Add(CellY);
	}
}

FJsonArray Cells;
FString HottestCell = "";
int32 MaxOccupancy = 0;

TArray<FString> CellCountsKeys;
CellCounts.GetKeys(CellCountsKeys);
for (int32 CellCountsIdx = 0; CellCountsIdx < CellCountsKeys.Num(); ++CellCountsIdx)
{
	FString Key = CellCountsKeys[CellCountsIdx];
	int32 Count = CellCounts[Key];
	if (Count > MaxOccupancy)
	{
		MaxOccupancy = Count;
		HottestCell = Key;
	}

	FJsonObject CellObj;
	CellObj.SetStringField("cellKey", Key);
	CellObj.SetNumberField("occupancy", Count);
	Cells.AddObject(CellObj);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("cellSizeCm", CellSizeCm);
Report.SetNumberField("pawnCount", Pawns.Num());
Report.SetNumberField("occupiedCellCount", CellKeys.Num());
Report.SetStringField("hottestCell", HottestCell);
Report.SetNumberField("maxOccupancy", MaxOccupancy);
Report.SetArrayField("cells", Cells);

FString OutPath = FPaths::ProjectSavedDir() + "QAReports/PlaytestHeatmapOccupancy.json";
CodeMode::WriteArtifact("qa_out_" + FPaths::GetCleanFilename(World.GetName().ToString()) + ".json", Report.SaveToString(false));
Report.SetStringField("reportPath", OutPath);

UE_LOGFMT(LogAngelscript, Log, "Playtest heatmap captured {} pawns across {} cells (hottest={}, count={}).", Pawns.Num(), CellKeys.Num(), HottestCell, MaxOccupancy);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

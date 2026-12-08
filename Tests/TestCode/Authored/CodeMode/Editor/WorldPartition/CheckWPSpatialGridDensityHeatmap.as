/**
 * @version v1
 * @summary Buckets world actors into a 2D spatial grid heatmap to detect over-dense streaming cells.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-wp-spatial-grid-density-heatmap
 */
/**
 * @begin check-wp-spatial-grid-density-heatmap
 * @summary Quantizes actor locations into 256-meter grid cells and flags hotspot cells exceeding the per-cell actor budget.
 * @topic CodeMode
 */
UWorld World = CodeMode::GetWorld();
if (World == nullptr)
{
	Throw("No active world bound for spatial grid density heatmap.");
}

const float64 CellSizeCm = 25600.0;
const int32 MaxActorsPerCell = 200;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TMap<FString, int32> CellCounts;
for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector Loc = Actor.GetActorLocation();
	int32 CellX = FMath::FloorToInt(Loc.X / CellSizeCm);
	int32 CellY = FMath::FloorToInt(Loc.Y / CellSizeCm);
	FString CellKey = FString::Format("{}_{}", CellX, CellY);

	int32 Prev = 0;
	CellCounts.Find(CellKey, Prev);
	CellCounts.Add(CellKey, Prev + 1);
}

FJsonArray Hotspots;
TArray<FString> CellKeys;
CellCounts.GetKeys(CellKeys);
for (int32 KeyIdx = 0; KeyIdx < CellKeys.Num(); ++KeyIdx)
{
	FString Key = CellKeys[KeyIdx];
	int32 Count = 0;
	if (CellCounts.Find(Key, Count) && Count > MaxActorsPerCell)
	{
		FJsonObject Spot;
		Spot.SetStringField("cell", Key);
		Spot.SetNumberField("actorCount", Count);
		Hotspots.AddObject(Spot);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("totalActors", AllActors.Num());
Report.SetNumberField("occupiedCells", CellKeys.Num());
Report.SetNumberField("hotspotCellCount", Hotspots.Num());
Report.SetArrayField("hotspots", Hotspots);

UE_LOGFMT(LogAngelscript, Log, "Bucketed {} actors across {} spatial cells ({} hotspots).", AllActors.Num(), CellKeys.Num(), Hotspots.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

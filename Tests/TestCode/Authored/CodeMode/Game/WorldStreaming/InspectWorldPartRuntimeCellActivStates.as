/**
 * @version v1
 * @summary Audits World Partition runtime cell activation states to count unloaded, loaded, and activated cells and detect stalled activation transitions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * inspect-world-part-runtime-cell-activ-states
 */
/**
 * @begin inspect-world-part-runtime-cell-activ-states
 * @summary Queries UWorldPartitionRuntimeHash cell states via WorldPartitionRuntimeDebug to flag cells stuck in Loaded without activating.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for World Partition cell activation audit.");
}

const float32 MaxLoadedNotActivatedSec = 6.0f;
TArray<FString> CellNames;
TArray<FString> CellStates;
TArray<float32> StateDurationsSec;
TArray<bool> IsAlwaysLoadedFlags;
WorldPartitionRuntimeDebug::GetRuntimeCellStates(World, CellNames, CellStates, StateDurationsSec, IsAlwaysLoadedFlags);

int32 UnloadedCount = 0;
int32 LoadedCount = 0;
int32 ActivatedCount = 0;
int32 StalledLoadedCount = 0;
FJsonArray StalledCells;

for (int32 Idx = 0; Idx < CellNames.Num(); ++Idx)
{
	FString State = CellStates[Idx];
	if (State == "Unloaded")
	{
		UnloadedCount += 1;
	}
	else if (State == "Loaded")
	{
		LoadedCount += 1;
		if (StateDurationsSec[Idx] > MaxLoadedNotActivatedSec)
		{
			StalledLoadedCount += 1;
			FJsonObject Item;
			Item.SetStringField("cellName", CellNames[Idx]);
			Item.SetNumberField("secondsInLoadedState", StateDurationsSec[Idx]);
			Item.SetBoolField("isAlwaysLoaded", IsAlwaysLoadedFlags[Idx]);
			StalledCells.AddObject(Item);
		}
	}
	else if (State == "Activated")
	{
		ActivatedCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalRuntimeCells", CellNames.Num());
Report.SetNumberField("unloadedCells", UnloadedCount);
Report.SetNumberField("loadedCells", LoadedCount);
Report.SetNumberField("activatedCells", ActivatedCount);
Report.SetNumberField("stalledLoadedCells", StalledLoadedCount);
Report.SetArrayField("stalledCells", StalledCells);

UE_LOGFMT(LogAngelscript, Log, "World Partition cell audit: {} activated, {} loaded ({} stalled), {} unloaded.", ActivatedCount, LoadedCount, StalledLoadedCount, UnloadedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

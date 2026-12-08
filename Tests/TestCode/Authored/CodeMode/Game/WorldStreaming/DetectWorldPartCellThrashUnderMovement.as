/**
 * @version v1
 * @summary Detects World Partition runtime cells oscillating rapidly between Loaded and Unloaded states along grid cell boundaries.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * detect-world-part-cell-thrash-under-movement
 */
/**
 * @begin detect-world-part-cell-thrash-under-movement
 * @summary Reads recent per-cell state transition counts via WorldPartitionRuntimeDebug to flag streaming hysteresis failures and boundary thrashing.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for World Partition cell thrashing audit.");
}

const float32 WindowSeconds = 30.0f;
const int32 ThrashTransitionThreshold = 4;

TArray<FString> CellNames;
TArray<int32> TransitionCounts;
TArray<FString> LastStates;
WorldPartitionRuntimeDebug::GetRecentCellTransitions(World, WindowSeconds, CellNames, TransitionCounts, LastStates);

int32 ThrashingCellCount = 0;
int32 PeakTransitions = 0;
FJsonArray ThrashingCells;

for (int32 Idx = 0; Idx < CellNames.Num(); ++Idx)
{
	int32 Count = TransitionCounts[Idx];
	if (Count > PeakTransitions)
	{
		PeakTransitions = Count;
	}
	if (Count >= ThrashTransitionThreshold)
	{
		ThrashingCellCount += 1;
		FJsonObject Item;
		Item.SetStringField("cellName", CellNames[Idx]);
		Item.SetNumberField("transitionsInWindow", Count);
		Item.SetStringField("lastState", LastStates[Idx]);
		ThrashingCells.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("windowSeconds", WindowSeconds);
Report.SetNumberField("thrashThreshold", ThrashTransitionThreshold);
Report.SetNumberField("observedCells", CellNames.Num());
Report.SetNumberField("thrashingCellCount", ThrashingCellCount);
Report.SetNumberField("peakTransitions", PeakTransitions);
Report.SetArrayField("thrashingCells", ThrashingCells);

UE_LOGFMT(LogAngelscript, Log, "World Partition thrashing audit: {} cells transitioned >= {} times in {}s (peak {}).", ThrashingCellCount, ThrashTransitionThreshold, WindowSeconds, PeakTransitions);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

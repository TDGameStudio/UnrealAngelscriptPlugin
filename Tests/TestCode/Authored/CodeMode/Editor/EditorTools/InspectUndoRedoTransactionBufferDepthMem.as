/**
 * @version v1
 * @summary Inspects GEditor UTransBuffer undo and redo stack depth, active transaction state, and total memory footprint in megabytes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * inspect-undo-redo-transaction-buffer-depth-and-memory
 */
/**
 * @begin inspect-undo-redo-transaction-buffer-depth-and-memory
 * @summary Queries UTransBuffer metrics from EditorTransactions to report queue length, undo/redo counts, and memory budget pressure.
 * @topic CodeMode
 */
FTransactionBufferStats Stats;
bool bHasTransBuffer = EditorTransactions::GetBufferStats(Stats);
if (!bHasTransBuffer)
{
	Throw("GEditor UTransBuffer is not initialized in this environment.");
}

float32 MemoryMB = float32(Stats.UsedMemoryBytes) / (1024.0f * 1024.0f);
float32 MaxMemoryMB = float32(Stats.MaxMemoryBytes) / (1024.0f * 1024.0f);
float32 UtilizationRatio = MaxMemoryMB > 0.0f ? (MemoryMB / MaxMemoryMB) : 0.0f;

bool bMemoryPressure = UtilizationRatio > 0.75f || MemoryMB > 256.0f;
if (bMemoryPressure)
{
	UE_LOGFMT(LogAngelscript, Warning, "Undo buffer memory usage is elevated: {} MB / {} MB ({} transactions).", MemoryMB, MaxMemoryMB, Stats.QueueLength);
}

FJsonObject Report;
Report.SetNumberField("queueLength", Stats.QueueLength);
Report.SetNumberField("undoCount", Stats.UndoCount);
Report.SetNumberField("redoCount", Stats.RedoCount);
Report.SetBoolField("isTransactionActive", Stats.bIsActiveTransaction);
Report.SetNumberField("usedMemoryMB", MemoryMB);
Report.SetNumberField("maxMemoryMB", MaxMemoryMB);
Report.SetNumberField("utilizationRatio", UtilizationRatio);
Report.SetBoolField("memoryPressureWarning", bMemoryPressure);

UE_LOGFMT(LogAngelscript, Log, "UTransBuffer depth: queue={}, undo={}, redo={}, memory={} MB.", Stats.QueueLength, Stats.UndoCount, Stats.RedoCount, MemoryMB);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

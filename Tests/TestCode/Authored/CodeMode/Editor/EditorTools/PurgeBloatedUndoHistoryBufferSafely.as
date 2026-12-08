/**
 * @version v1
 * @summary Safely clears bloated UTransBuffer undo history when memory exceeds threshold while guarding against active nested transactions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * purge-bloated-undo-history-buffer-safely
 */
/**
 * @begin purge-bloated-undo-history-buffer-safely
 * @summary Checks UTransBuffer memory against a 256 MB threshold and calls EditorTransactions::ResetBuffer only when no transaction is active.
 * @topic CodeMode
 */
float32 ThresholdMB = 256.0f;
FTransactionBufferStats BeforeStats;
if (!EditorTransactions::GetBufferStats(BeforeStats))
{
	Throw("UTransBuffer is unavailable.");
}

float32 BeforeMB = float32(BeforeStats.UsedMemoryBytes) / (1024.0f * 1024.0f);
bool bPurged = false;
FString SkipReason = "";

if (BeforeStats.bIsActiveTransaction)
{
	SkipReason = "Skipped reset because an editor transaction is currently active.";
	UE_LOGFMT(LogAngelscript, Warning, "{}", SkipReason);
}
else if (BeforeMB < ThresholdMB)
{
	SkipReason = "Undo buffer memory is within threshold; no purge needed.";
}
else
{
	bPurged = EditorTransactions::ResetBuffer("CodeMode memory hygiene purge");
}

FTransactionBufferStats AfterStats;
EditorTransactions::GetBufferStats(AfterStats);
float32 AfterMB = float32(AfterStats.UsedMemoryBytes) / (1024.0f * 1024.0f);

FJsonObject Report;
Report.SetNumberField("thresholdMB", ThresholdMB);
Report.SetNumberField("beforeMemoryMB", BeforeMB);
Report.SetNumberField("afterMemoryMB", AfterMB);
Report.SetNumberField("beforeQueueLength", BeforeStats.QueueLength);
Report.SetNumberField("afterQueueLength", AfterStats.QueueLength);
Report.SetBoolField("purged", bPurged);
Report.SetStringField("note", SkipReason);

UE_LOGFMT(LogAngelscript, Log, "Undo buffer check: before={} MB, after={} MB, purged={}.", BeforeMB, AfterMB, bPurged);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

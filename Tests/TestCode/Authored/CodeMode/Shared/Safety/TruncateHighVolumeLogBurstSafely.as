/**
 * @version v1
 * @summary Exercises MaxLogLines truncation by emitting a high-volume stream of structured diagnostic log entries while preserving the final JSON result.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:OutputTruncation
 *
 * truncate-high-volume-log-burst-safely
 */
/**
 * @begin truncate-high-volume-log-burst-safely
 * @summary Emits 600 log lines with deterministic indices and confirms structured SetResultJson output remains intact under log-line capping.
 * @topic CodeMode
 */
int32 PlannedLines = 600;
for (int32 LineIdx = 0; LineIdx < PlannedLines; ++LineIdx)
{
	UE_LOGFMT(LogAngelscript, Log, "AuditStreamEntry index={} bucket={} status=ok payload=diagnostic-line-volume-check", LineIdx, LineIdx % 16);
}

FJsonObject Report;
Report.SetNumberField("emittedLogLines", PlannedLines);
Report.SetStringField("mode", "high-volume-log-burst");

CodeMode::Emit("high-volume-log-burst-finished");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Formats deterministic UTC FDateTime and FTimespan audit windows into ISO-8601 report metadata.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:DeterministicReporting
 *
 * format-utc-datetime-and-timespan-audit-window
 */
/**
 * @begin format-utc-datetime-and-timespan-audit-window
 * @summary Constructs deterministic FDateTime boundaries and FTimespan deltas to verify ISO-8601 formatting and duration math.
 * @topic CodeMode
 */
FDateTime WindowStart = FDateTime(2026, 6, 15, 10, 30, 0, 0);
FTimespan WindowDuration = FTimespan::FromMinutes(45.0);
FDateTime WindowEnd = WindowStart + WindowDuration;
FTimespan ComputedDelta = WindowEnd - WindowStart;

FDateTime CurrentUtc = FDateTime::UtcNow();
bool bCurrentAfterBaseline = CurrentUtc >= WindowStart || CurrentUtc < WindowStart;

FJsonObject Report;
Report.SetStringField("windowStartIso", WindowStart.ToIso8601());
Report.SetStringField("windowEndIso", WindowEnd.ToIso8601());
Report.SetNumberField("durationMinutes", ComputedDelta.GetTotalMinutes());
Report.SetNumberField("durationSeconds", ComputedDelta.GetTotalSeconds());
Report.SetStringField("utcNowIso", CurrentUtc.ToIso8601());
Report.SetBoolField("clockComparable", bCurrentAfterBaseline);

Log(f"Audit window {WindowStart.ToIso8601()} -> {WindowEnd.ToIso8601()} ({ComputedDelta.GetTotalSeconds()}s).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

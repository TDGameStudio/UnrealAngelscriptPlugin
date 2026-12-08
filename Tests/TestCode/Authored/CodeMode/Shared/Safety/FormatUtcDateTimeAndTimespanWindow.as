/**
 * @version v1
 * @summary Formats deterministic UTC FDateTime and FTimespan audit windows into ISO-8601 report metadata.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DeterministicReporting
 *
 * format-utc-date-time-and-timespan-window
 */
/**
 * @begin format-utc-date-time-and-timespan-window
 * @summary Constructs deterministic FDateTime boundaries and FTimespan deltas to verify ISO-8601 formatting and duration math.
 * @topic CodeMode
 */
FDateTime WindowStart = FDateTime(2026, 6, 15, 10, 30, 0, 0);
FTimespan WindowDuration = FTimespan::FromMinutes(45.0);
FDateTime WindowEnd = WindowStart + WindowDuration;
FTimespan ComputedDelta = WindowEnd - WindowStart;

FDateTime CurrentUtc = FDateTime::UtcNow();
bool bCurrentAfterBaseline = CurrentUtc.GetTicks() >= WindowStart.GetTicks() || CurrentUtc.GetTicks() < WindowStart.GetTicks();

FJsonObject Report;
Report.SetStringField("windowStartIso", WindowStart.ToIso8601());
Report.SetStringField("windowEndIso", WindowEnd.ToIso8601());
Report.SetNumberField("durationMinutes", ComputedDelta.GetTotalMinutes());
Report.SetNumberField("durationSeconds", ComputedDelta.GetTotalSeconds());
Report.SetStringField("utcNowIso", CurrentUtc.ToIso8601());
Report.SetBoolField("clockComparable", bCurrentAfterBaseline);

UE_LOGFMT(LogAngelscript, Log, "Audit window {} -> {} ({}s).", WindowStart.ToIso8601(), WindowEnd.ToIso8601(), ComputedDelta.GetTotalSeconds());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @version v1
 * @summary Exercises deterministic MaxSteps execution abort via a tight arithmetic for loop that exceeds the configured step ceiling.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:TimedOut
 * @topic CodeModeNegative
 * @topic Cap:ExecutionSafety
 *
 * abort-tight-deterministic-for-loop-at-max-steps
 */
/**
 * @begin abort-tight-deterministic-for-loop-at-max-steps
 * @summary Runs a deterministic 500-million-iteration XOR accumulation loop after logging a start marker to trigger LineCallback MaxSteps abort.
 * @topic CodeMode
 */
UE_LOGFMT(LogAngelscript, Log, "Starting deterministic tight-loop step-limit verification.");

int64 Accumulator = 17;
for (int32 Step = 0; Step < 500000000; ++Step)
{
	Accumulator = (Accumulator ^ (Step * 31)) + (Step & 7);
}

FJsonObject Report;
Report.SetNumberField("accumulator", float64(Accumulator));
UE_LOGFMT(LogAngelscript, Log, "Completed tight loop with accumulator={}.", Accumulator);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */

/**
 * @summary Exercises wall-clock timeout abort on an unbounded while loop while preserving diagnostic logs emitted prior to stalling.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:TimedOut, CodeModeNegative, Cap:ExecutionSafety
 */

/**
 * @begin abort-unbounded-while-loop-partial-logs
 * @summary Logs initial progress milestones and then enters a non-terminating rolling-hash while loop to verify timeout abort preserves partial logs.
 * @topic CodeMode
 */
UE_LOGFMT(LogAngelscript, Log, "Safety checkpoint: initializing rolling-hash spin test.");
UE_LOGFMT(LogAngelscript, Log, "Safety checkpoint: entering unbounded while loop for timeout verification.");

int64 RollingHash = 1469598103;
int32 Iteration = 0;

while (true)
{
	RollingHash = ((RollingHash * 16777619) ^ Iteration) & 2147483647;
	Iteration += 1;
	if (Iteration > 10000000)
	{
		Iteration = 0;
	}
}

CodeMode::Emit(FString::Format("unreachable-hash={}", RollingHash));
/** @end */

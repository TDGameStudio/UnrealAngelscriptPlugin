/**
 * @version v1
 * @summary Verifies deterministic MaxSteps termination on an oversized for loop while preserving periodic milestone logs.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:TimedOut
 * @topic Cap:ExecutionGuard
 *
 * abort-runaway-for-loop-at-step-budget-ceiling
 */
/**
 * @begin abort-runaway-for-loop-at-step-budget-ceiling
 * @summary Runs a one-billion-iteration arithmetic for loop that emits early progress logs before tripping the MaxSteps execution guard.
 * @topic CodeMode
 */
UE_LOGFMT(LogAngelscript, Log, "RunawayGuard[for]: starting oversized deterministic scan.");
int64 Digest = 0;

for (int32 Iteration = 0; Iteration < 1000000000; ++Iteration)
{
	Digest += (Iteration & 63);
	if (Iteration == 0 || Iteration == 1000 || Iteration == 10000)
	{
		UE_LOGFMT(LogAngelscript, Log, "RunawayGuard[for]: milestone iteration={} digest={}", Iteration, Digest);
	}
}

CodeMode::Emit(FString::Format("unreachable-digest={}", Digest));
/** @end */

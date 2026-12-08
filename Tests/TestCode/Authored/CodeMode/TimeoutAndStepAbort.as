/**
 * @version v1
 * @summary Timeout and MaxSteps abort guardrails preserving partial logs emitted before runaway loops terminate.
 * @topic CodeMode
 * @topic CodeModeBind
 *
 * infinite-loop-preserves-partial-logs
 * tight-loop-exceeds-max-steps
 */
/**
 * @begin infinite-loop-preserves-partial-logs
 * @summary Statements snippet logging progress lines before entering an unbounded while(true) loop so TimedOut abort retains prior logs.
 * @topic CodeMode
 */
UE_LOGFMT(LogAngelscript, Log, "Checkpoint alpha: preparing runaway guard test.");
UE_LOGFMT(LogAngelscript, Log, "Checkpoint beta: entering unbounded loop.");
int32 SpinCounter = 0;
while (true)
{
	SpinCounter += 1;
	if (SpinCounter == 1000000)
	{
		SpinCounter = 0;
	}
}
CodeMode::Emit("unreachable-after-timeout");
/** @end */
/**
 * @begin tight-loop-exceeds-max-steps
 * @summary Statements snippet running a large deterministic arithmetic loop designed to trip MaxSteps cleanly via LineCallback.
 * @topic CodeMode
 */
UE_LOGFMT(LogAngelscript, Log, "Starting bounded step-limit stress loop.");
int64 Checksum = 0;
for (int32 Iteration = 0; Iteration < 200000000; ++Iteration)
{
	Checksum += (Iteration & 15);
}
CodeMode::Emit(FString::Format("checksum={}", Checksum));
/** @end */

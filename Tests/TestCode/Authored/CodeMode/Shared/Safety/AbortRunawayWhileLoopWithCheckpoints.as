/**
 * @version v1
 * @summary Verifies that an unbounded while loop aborts cleanly at step or timeout limits while preserving prior checkpoint logs.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:TimedOut
 * @topic Cap:ExecutionGuard
 *
 * abort-runaway-while-loop-with-checkpoints
 */
/**
 * @begin abort-runaway-while-loop-with-checkpoints
 * @summary Emits structured pre-loop checkpoints before entering an infinite while(true) loop so timeout or step abort retains prior logs.
 * @topic CodeMode
 */
UE_LOGFMT(LogAngelscript, Log, "RunawayGuard[while]: checkpoint-1 initialized.");
UE_LOGFMT(LogAngelscript, Log, "RunawayGuard[while]: checkpoint-2 entering unbounded spin.");
CodeMode::Emit("while-loop-checkpoint-emitted");

int32 Accumulator = 1;
while (true)
{
	Accumulator = (Accumulator * 31 + 7) & 0xFFFF;
}

CodeMode::Emit("unreachable-after-while-abort");
/** @end */

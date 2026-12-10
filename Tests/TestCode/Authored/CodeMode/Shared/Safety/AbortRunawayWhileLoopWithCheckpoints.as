/**
 * @summary Verifies that an unbounded while loop aborts cleanly at step or timeout limits while preserving prior checkpoint logs.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:TimedOut, Cap:ExecutionGuard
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

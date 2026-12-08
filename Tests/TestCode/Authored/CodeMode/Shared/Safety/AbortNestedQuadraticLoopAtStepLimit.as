/**
 * @version v1
 * @summary Exercises step-limit abort inside a quadratic nested loop while verifying outer-loop progress logs are retained.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:TimedOut
 * @topic CodeModeNegative
 * @topic Cap:ExecutionSafety
 *
 * abort-nested-quadratic-loop-at-step-limit
 */
/**
 * @begin abort-nested-quadratic-loop-at-step-limit
 * @summary Executes a large nested row-by-column matrix scan that logs periodic outer checkpoints before tripping the execution step guardrail.
 * @topic CodeMode
 */
UE_LOGFMT(LogAngelscript, Log, "Starting nested quadratic matrix scan guardrail test.");

int64 PairSum = 0;
for (int32 Row = 0; Row < 50000; ++Row)
{
	if ((Row % 500) == 0)
	{
		UE_LOGFMT(LogAngelscript, Log, "Nested loop checkpoint row={} partialSum={}.", Row, PairSum);
	}
	for (int32 Col = 0; Col < 50000; ++Col)
	{
		PairSum += ((Row + Col) & 31);
	}
}

CodeMode::Emit(FString::Format("nested-scan-finished={}", PairSum));
/** @end */

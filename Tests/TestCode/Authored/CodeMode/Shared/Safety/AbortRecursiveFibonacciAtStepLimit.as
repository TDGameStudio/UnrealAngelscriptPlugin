/**
 * @version v1
 * @summary Exercises execution step-limit and recursion abort on an exponential branching recursive function in FullSource mode.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:TimedOut
 * @topic CodeModeNegative
 * @topic Cap:ExecutionSafety
 *
 * abort-recursive-fibonacci-at-step-limit
 */
/**
 * @begin abort-recursive-fibonacci-at-step-limit
 * @summary Defines an unmemoized recursive branching helper in FullSource and invokes it at depth 40 to trigger step-limit abort cleanly.
 * @topic CodeMode
 */
int64 ComputeRecursiveBranch(int32 Depth)
{
	if (Depth <= 1)
	{
		return Depth;
	}
	return ComputeRecursiveBranch(Depth - 1) + ComputeRecursiveBranch(Depth - 2);
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Entering exponential recursive branch guard test at depth=40.");
	int64 Result = ComputeRecursiveBranch(40);
	UE_LOGFMT(LogAngelscript, Log, "Recursive branch completed unexpectedly with result={}.", Result);
	CodeMode::Emit(FString::Format("result={}", Result));
}
/** @end */

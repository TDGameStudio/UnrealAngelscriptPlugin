/**
 * @version v1
 * @summary Exercises execution step-limit and recursion abort on an exponential branching recursive function in FullSource mode.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:ExecutionSafety
 *
 * abort-deep-recursive-fibonacci-at-step-or-stack-limit
 */
/**
 * @begin abort-deep-recursive-fibonacci-at-step-or-stack-limit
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
	Log("Entering exponential recursive branch guard test at depth=40.");
	int64 Result = ComputeRecursiveBranch(40);
	Log(f"Recursive branch completed unexpectedly with result={Result}.");
	CodeMode::Emit(f"result={Result}");
}
/** @end */

/**
 * @version v1
 * @summary Verifies fail-closed bytecode rejection when a FullSource helper function pointer is assigned directly to a local handle.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Cap:FuncPtrEscapeGuard
 *
 * reject-funcptr-escape-via-direct-variable-assign
 */
/**
 * @begin reject-funcptr-escape-via-direct-variable-assign
 * @summary Captures a transient local helper via @ComputeGuardScore direct assignment to trigger asBC_FuncPtr bytecode rejection.
 * @topic CodeMode
 */
int32 ComputeGuardScore(int32 BaseValue)
{
	return (BaseValue * 3) + 1;
}

void Main()
{
	auto EscapedHandle = @ComputeGuardScore;
	if (EscapedHandle != nullptr)
	{
		Log("Direct function pointer capture must be rejected fail-closed.");
	}
}
/** @end */

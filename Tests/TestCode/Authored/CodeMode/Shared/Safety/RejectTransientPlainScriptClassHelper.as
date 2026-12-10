/**
 * @summary Verifies fail-closed rejection of a plain non-reflected script class helper in a transient Code Mode module.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:GuardReject, Cap:TypeDeclarationGuard
 */

/**
 * @begin reject-transient-plain-script-class-helper
 * @summary Declares a pure AngelScript helper class with stateful methods in FullSource mode so transient type guards reject it.
 * @topic CodeMode
 */
class FTransientScratchCounter
{
	int32 RunningTotal = 0;

	void Accumulate(int32 Delta)
	{
		RunningTotal += Delta;
	}
}

void Main()
{
	FTransientScratchCounter Counter;
	Counter.Accumulate(7);
	UE_LOGFMT(LogAngelscript, Log, "Plain script class total={}", Counter.RunningTotal);
}
/** @end */

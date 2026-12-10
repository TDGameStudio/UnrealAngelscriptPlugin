/**
 * @summary Verifies fail-closed rejection of a plain non-reflected AngelScript class declared inside a transient Code Mode module.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:GuardReject, Cap:TypeDeclarationGuard
 */

/**
 * @begin reject-plain-script-class-in-transient-module
 * @summary Attempts to declare a pure script helper class with state and methods in FullSource mode to verify fail-closed rejection.
 * @topic CodeMode
 */
class FLocalScratchAccumulator
{
	int32 Total = 0;

	void AddSample(int32 Value)
	{
		Total += Value;
	}
}

void Main()
{
	FLocalScratchAccumulator Acc;
	Acc.AddSample(12);
	UE_LOGFMT(LogAngelscript, Log, "Plain script class total={}", Acc.Total);
}
/** @end */

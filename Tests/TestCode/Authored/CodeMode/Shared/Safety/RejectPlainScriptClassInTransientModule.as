/**
 * @version v1
 * @summary Verifies fail-closed rejection of a plain non-reflected AngelScript class declared inside a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-plain-script-class-in-transient-module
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

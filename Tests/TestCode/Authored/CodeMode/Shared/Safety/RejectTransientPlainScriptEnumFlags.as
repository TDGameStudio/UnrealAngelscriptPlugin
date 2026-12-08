/**
 * @version v1
 * @summary Verifies fail-closed rejection of a plain non-reflected script enum with explicit discriminants in a transient module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-transient-plain-script-enum-flags
 */
/**
 * @begin reject-transient-plain-script-enum-flags
 * @summary Declares a plain AngelScript enum with bitmask discriminants in FullSource mode to verify fail-closed rejection.
 * @topic CodeMode
 */
enum ETransientScratchPhase
{
	None = 0,
	Discovery = 1,
	Validation = 2,
	Report = 4
}

void Main()
{
	int32 PhaseMask = int32(ETransientScratchPhase::Discovery) | int32(ETransientScratchPhase::Report);
	UE_LOGFMT(LogAngelscript, Log, "Plain script enum mask={}", PhaseMask);
}
/** @end */

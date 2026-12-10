/**
 * @summary Verifies fail-closed rejection of a plain non-reflected AngelScript enum declared inside a transient Code Mode module.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:GuardReject, Cap:TypeDeclarationGuard
 */

/**
 * @begin reject-plain-script-enum-in-transient-module
 * @summary Attempts to declare a pure AngelScript enum in FullSource mode so transient module type guards block it before execution.
 * @topic CodeMode
 */
enum ELocalAuditPhase
{
	Discover,
	Inspect,
	Finalize
}

void Main()
{
	ELocalAuditPhase Phase = ELocalAuditPhase::Discover;
	UE_LOGFMT(LogAngelscript, Log, "Plain script enum phase={}", int32(Phase));
}
/** @end */

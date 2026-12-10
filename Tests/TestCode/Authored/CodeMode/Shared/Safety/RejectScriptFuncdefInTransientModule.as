/**
 * @summary Verifies fail-closed rejection of an AngelScript funcdef delegate type declaration inside a transient Code Mode module.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:CompileFailed, Cap:TypeDeclarationGuard
 */

/**
 * @begin reject-script-funcdef-in-transient-module
 * @summary Attempts to declare a funcdef predicate type in FullSource mode so transient delegate type creation is blocked fail-closed.
 * @topic CodeMode
 */
funcdef bool FTransientFilterPredicate(int32 CandidateIndex);

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient funcdef declaration must fail closed before execution.");
}
/** @end */

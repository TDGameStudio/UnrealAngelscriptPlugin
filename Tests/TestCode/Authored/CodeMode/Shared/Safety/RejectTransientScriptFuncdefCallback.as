/**
 * @summary Verifies fail-closed rejection of a script funcdef callback signature declared inside a transient Code Mode module.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:CompileFailed, Cap:TypeDeclarationGuard
 */

/**
 * @begin reject-transient-script-funcdef-callback
 * @summary Declares a parameterized AngelScript funcdef predicate in FullSource mode so transient module type guards reject it fail-closed.
 * @topic CodeMode
 */
funcdef bool FTransientFilterPredicate(int32 CandidateScore);

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient script funcdef declaration must fail closed before execution.");
}
/** @end */

/**
 * @summary Verifies fail-closed bytecode rejection when a FullSource snippet captures a transient local function pointer via asBC_FuncPtr.
 * @topic CodeMode, GameHost, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:CompileFailed, Cap:FuncPtrEscapeGuard
 */

/**
 * @begin reject-func-ptr-escape-via-local-handle
 * @summary Defines a local predicate function and takes its function handle with @EvaluateTransientPredicate to trigger asBC_FuncPtr escape rejection.
 * @topic CodeMode
 */
bool EvaluateTransientPredicate(int32 CandidateScore)
{
	return CandidateScore > 50;
}

void Main()
{
	auto PredicateRef = @EvaluateTransientPredicate;
	if (PredicateRef != nullptr)
	{
		UE_LOGFMT(LogAngelscript, Log, "Captured transient function pointer must never pass bytecode verification.");
	}
}
/** @end */

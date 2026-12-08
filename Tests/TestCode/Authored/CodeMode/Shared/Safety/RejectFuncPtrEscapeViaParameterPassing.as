/**
 * @version v1
 * @summary Verifies fail-closed bytecode rejection when a FullSource helper function pointer is passed as a callback argument.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:CompileFailed
 * @topic Cap:FuncPtrEscapeGuard
 *
 * reject-funcptr-escape-via-parameter-passing
 */
/**
 * @begin reject-funcptr-escape-via-parameter-passing
 * @summary Passes a transient local helper reference (@FilterByThreshold) as an argument to trigger asBC_FuncPtr escape rejection.
 * @topic CodeMode
 */
bool FilterByThreshold(int32 Value)
{
	return Value >= 50;
}

void DispatchFilterCheck(const FString& Tag, bool bHasCandidate)
{
	UE_LOGFMT(LogAngelscript, Log, "Dispatching filter check for {} candidate={}", Tag, bHasCandidate);
}

void Main()
{
	auto PredicateRef = @FilterByThreshold;
	DispatchFilterCheck("ThresholdGuard", PredicateRef != nullptr);
}
/** @end */

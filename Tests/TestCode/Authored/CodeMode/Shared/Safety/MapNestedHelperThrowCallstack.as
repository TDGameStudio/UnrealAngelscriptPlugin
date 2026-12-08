/**
 * @version v1
 * @summary Exercises runtime Throw propagation from a nested FullSource helper function to verify multi-frame exception line mapping.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecutionException
 * @topic CodeModeNegative
 * @topic Cap:RuntimeExceptions
 *
 * map-nested-helper-throw-callstack
 */
/**
 * @begin map-nested-helper-throw-callstack
 * @summary Calls ValidateAuditConfig which delegates to AssertNonEmptyScope and invokes Throw on an empty scope string.
 * @topic CodeMode
 */
void AssertNonEmptyScope(FString ScopeName)
{
	if (ScopeName.IsEmpty())
	{
		Throw("Audit scope name cannot be empty inside AssertNonEmptyScope.");
	}
}

void ValidateAuditConfig(FString ScopeName, int32 MaxItems)
{
	UE_LOGFMT(LogAngelscript, Log, "Validating audit config maxItems={}.", MaxItems);
	AssertNonEmptyScope(ScopeName);
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Starting nested helper exception propagation test.");
	ValidateAuditConfig("", 100);
	CodeMode::Emit("unreachable-after-nested-throw");
}
/** @end */

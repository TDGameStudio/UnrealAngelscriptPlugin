/**
 * @version v1
 * @summary Verifies fail-closed bytecode rejection when a FullSource helper function pointer is captured for container storage.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:CompileFailed
 * @topic Cap:FuncPtrEscapeGuard
 *
 * reject-funcptr-escape-via-container-storage
 */
/**
 * @begin reject-funcptr-escape-via-container-storage
 * @summary Attempts to take two transient local helper function handles via @OnAuditEnter and @OnAuditExit for deferred collection storage.
 * @topic CodeMode
 */
void OnAuditEnter()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient enter callback must never escape into storage.");
}

void OnAuditExit()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient exit callback must never escape into storage.");
}

void Main()
{
	auto FirstHandler = @OnAuditEnter;
	auto SecondHandler = @OnAuditExit;
	if (FirstHandler != nullptr && SecondHandler != nullptr)
	{
		UE_LOGFMT(LogAngelscript, Log, "Captured transient handlers for deferred dispatch.");
	}
}
/** @end */

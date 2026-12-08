/**
 * @version v1
 * @summary Verifies fail-closed rejection of a UENUM declaration inside a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-transient-uenum-severity-declaration
 */
/**
 * @begin reject-transient-uenum-severity-declaration
 * @summary Attempts to declare a reflected UENUM severity type in FullSource mode so transient enum registration is rejected fail-closed.
 * @topic CodeMode
 */
UENUM()
enum ETransientAuditSeverity
{
	Info,
	Warning,
	Critical
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient UENUM declaration must fail closed before execution.");
}
/** @end */

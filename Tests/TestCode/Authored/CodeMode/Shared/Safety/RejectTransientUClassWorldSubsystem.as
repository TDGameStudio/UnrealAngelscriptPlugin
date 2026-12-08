/**
 * @version v1
 * @summary Verifies fail-closed rejection of a reflected UCLASS world subsystem declared inside a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-transient-uclass-world-subsystem
 */
/**
 * @begin reject-transient-uclass-world-subsystem
 * @summary Declares a UScriptWorldSubsystem subclass in FullSource mode to verify transient subsystem registration is blocked fail-closed.
 * @topic CodeMode
 */
UCLASS()
class UTransientGuardWorldSubsystem : UScriptWorldSubsystem
{
	UPROPERTY()
	bool bAuditActive = false;
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient world subsystem declaration must be rejected fail-closed.");
}
/** @end */

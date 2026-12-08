/**
 * @version v1
 * @summary Verifies fail-closed rejection of a reflected UENUM(BlueprintType) declaration in a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-transient-uenum-blueprint-type
 */
/**
 * @begin reject-transient-uenum-blueprint-type
 * @summary Declares a reflected UENUM with UMETA display names in FullSource mode to verify fail-closed transient enum rejection.
 * @topic CodeMode
 */
UENUM(BlueprintType)
enum ETransientGuardState
{
	Idle,
	Scanning,
	Blocked
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient UENUM(BlueprintType) declaration must be rejected fail-closed.");
}
/** @end */

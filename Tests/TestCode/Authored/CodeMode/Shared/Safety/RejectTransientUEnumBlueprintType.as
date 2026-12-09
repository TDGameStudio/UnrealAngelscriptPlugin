/**
 * @summary Verifies fail-closed rejection of a reflected UENUM(BlueprintType) declaration in a transient Code Mode module.
 * @topic CodeMode, GameHost, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:GuardReject, Cap:TypeDeclarationGuard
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

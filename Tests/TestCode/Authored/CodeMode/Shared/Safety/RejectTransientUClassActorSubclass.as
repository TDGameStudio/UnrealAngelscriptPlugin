/**
 * @version v1
 * @summary Verifies fail-closed rejection of a reflected UCLASS AActor subclass declared in a transient Code Mode module.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:GuardReject
 * @topic Cap:TypeDeclarationGuard
 *
 * reject-transient-uclass-actor-subclass
 */
/**
 * @begin reject-transient-uclass-actor-subclass
 * @summary Declares a UCLASS actor subclass with UPROPERTY and UFUNCTION members in FullSource mode to trigger fail-closed type rejection.
 * @topic CodeMode
 */
UCLASS()
class ATransientGuardActor : AActor
{
	UPROPERTY()
	int32 GuardScore = 0;

	UFUNCTION()
	void ResetGuardScore()
	{
		GuardScore = 0;
	}
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient UCLASS AActor declaration must be rejected fail-closed before execution.");
}
/** @end */

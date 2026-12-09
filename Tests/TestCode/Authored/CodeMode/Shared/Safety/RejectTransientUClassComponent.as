/**
 * @summary Verifies fail-closed rejection of a UCLASS UActorComponent subclass declared inside a transient Code Mode module.
 * @topic CodeMode, GameHost, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:GuardReject, Cap:TypeDeclarationGuard
 */

/**
 * @begin reject-transient-u-class-component
 * @summary Attempts to register a UCLASS UActorComponent subclass in FullSource mode so the compiler guard rejects it before UClass creation.
 * @topic CodeMode
 */
UCLASS()
class UTransientAuditComponent : UActorComponent
{
	UPROPERTY()
	int32 AuditCounter = 0;
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient UActorComponent declaration must fail closed before execution.");
}
/** @end */
